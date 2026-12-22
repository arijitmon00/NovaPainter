#include "vulkan_viewport_widget.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QVector3D>
#include <algorithm>
#include <utility>

#ifdef NOVA_WITH_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#endif

namespace nova::ui {
VulkanViewportWidget::VulkanViewportWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 240);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    if (!instance_.create()) {
        error_ = QStringLiteral("Could not create a Vulkan instance. Check the Vulkan driver and SDK/runtime.");
        layout->addWidget(new QLabel(error_, this));
        return;
    }
    window_ = new VulkanViewportWindow();
    window_->setVulkanInstance(&instance_);
    container_ = QWidget::createWindowContainer(window_, this);
    container_->setMinimumSize(320, 240);
    layout->addWidget(container_);
    connect(window_, &VulkanViewportWindow::triangleSelected,
            this, &VulkanViewportWidget::triangleSelected);
}

VulkanViewportWidget::~VulkanViewportWidget() {
    // The QVulkanWindow must be destroyed before its QVulkanInstance.
    delete container_;
    container_ = nullptr;
    window_ = nullptr;
}

bool VulkanViewportWidget::isVulkanAvailable() const noexcept {
    return window_ != nullptr;
}

QString VulkanViewportWidget::errorString() const { return error_; }

void VulkanViewportWidget::setMesh(const nova::import::AssimpUvMesh& source) {
    if (!window_) return;
    nova::ui::ViewportMeshData output;
    if (source.source_vertex_indices.empty() || source.indices.empty()) {
        error_ = QStringLiteral("The generated mesh has no UV vertices or triangle indices.");
        return;
    }
    output.vertices.resize(source.source_vertex_indices.size());
    for (std::size_t i = 0; i < source.source_vertex_indices.size(); ++i) {
        const auto sourceIndex = source.source_vertex_indices[i];
        if (sourceIndex >= source.positions.size()) {
            error_ = QStringLiteral("UV source-vertex mapping contains an invalid index.");
            return;
        }
        const auto& p = source.positions[sourceIndex];
        auto& vertex = output.vertices[i];
        vertex.position[0] = p.x;
        vertex.position[1] = p.y;
        vertex.position[2] = p.z;
    }
    output.indices = source.indices;
    if (output.indices.size() % 3U != 0U) {
        error_ = QStringLiteral("Generated mesh index count is not divisible by three.");
        return;
    }
    for (std::size_t i = 0; i + 2 < output.indices.size(); i += 3) {
        const auto a = output.indices[i], b = output.indices[i + 1], c = output.indices[i + 2];
        if (a >= output.vertices.size() || b >= output.vertices.size() || c >= output.vertices.size()) {
            error_ = QStringLiteral("Generated mesh contains an out-of-range index.");
            return;
        }
        const auto point = [&output](std::uint32_t index) {
            const auto& v = output.vertices[index];
            return QVector3D(v.position[0], v.position[1], v.position[2]);
        };
        const QVector3D normal = QVector3D::crossProduct(point(b) - point(a), point(c) - point(a));
        for (const auto index : {a, b, c}) {
            output.vertices[index].normal[0] += normal.x();
            output.vertices[index].normal[1] += normal.y();
            output.vertices[index].normal[2] += normal.z();
        }
    }
    for (auto& vertex : output.vertices) {
        QVector3D normal(vertex.normal[0], vertex.normal[1], vertex.normal[2]);
        if (normal.lengthSquared() > 1.0e-16F) normal.normalize();
        else normal = QVector3D(0.0F, 1.0F, 0.0F);
        vertex.normal[0] = normal.x();
        vertex.normal[1] = normal.y();
        vertex.normal[2] = normal.z();
    }
    window_->setMesh(std::move(output));
    window_->fitToView();
    error_.clear();
}

void VulkanViewportWidget::setSelectedTriangle(quint32 triangleIndex) {
    if (window_) window_->setSelectedTriangle(static_cast<std::int64_t>(triangleIndex));
}

void VulkanViewportWidget::fitToView() {
    if (window_) window_->fitToView();
}

#ifdef NOVA_WITH_ASSIMP
bool VulkanViewportWidget::loadModelFile(const QString& filePath,
    nova::import::AssimpUvMesh* generatedMesh, const nova::uv::UnwrapOptions& options) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(filePath.toStdString(),
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_ValidateDataStructure);
    if (!scene || !scene->mRootNode || scene->mNumMeshes == 0) {
        error_ = QString::fromStdString(importer.GetErrorString());
        return false;
    }
    nova::import::AssimpUvMesh combined;
    for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        const aiMesh* source = scene->mMeshes[meshIndex];
        if (!source) continue;
        auto unwrapped = nova::import::generate_uvs_for_assimp_mesh(*source, options);
        if (!unwrapped.success) {
            error_ = QStringLiteral("UV unwrap failed for mesh %1: %2")
                .arg(meshIndex).arg(QString::fromStdString(unwrapped.error));
            return false;
        }
        const std::uint32_t vertexOffset =
            static_cast<std::uint32_t>(combined.source_vertex_indices.size());
        const std::uint32_t positionOffset =
            static_cast<std::uint32_t>(combined.positions.size());
        combined.positions.insert(combined.positions.end(),
            unwrapped.mesh.positions.begin(), unwrapped.mesh.positions.end());
        combined.source_vertex_indices.reserve(combined.source_vertex_indices.size() +
            unwrapped.mesh.source_vertex_indices.size());
        for (const auto localSource : unwrapped.mesh.source_vertex_indices)
            combined.source_vertex_indices.push_back(positionOffset + localSource);
        combined.uvs.insert(combined.uvs.end(),
            unwrapped.mesh.uvs.begin(), unwrapped.mesh.uvs.end());
        for (const auto index : unwrapped.mesh.indices)
            combined.indices.push_back(vertexOffset + index);
        combined.atlas_width = std::max(combined.atlas_width, unwrapped.mesh.atlas_width);
        combined.atlas_height = std::max(combined.atlas_height, unwrapped.mesh.atlas_height);
        combined.chart_count += unwrapped.mesh.chart_count;
    }
    if (combined.indices.empty()) {
        error_ = QStringLiteral("No renderable mesh data was found in the selected model.");
        return false;
    }
    setMesh(combined);
    if (!error_.isEmpty()) return false;
    if (generatedMesh) *generatedMesh = std::move(combined);
    return true;
}
#endif
} // namespace nova::ui

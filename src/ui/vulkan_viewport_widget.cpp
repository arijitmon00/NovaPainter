#include "vulkan_viewport_widget.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QVector3D>
#include <algorithm>
#include <limits>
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
    // Destroy the QVulkanWindow before its QVulkanInstance member.
    delete container_;
    container_ = nullptr;
    window_ = nullptr;
}

bool VulkanViewportWidget::isVulkanAvailable() const noexcept {
    return window_ != nullptr;
}

QString VulkanViewportWidget::errorString() const { return error_; }

void VulkanViewportWidget::setMesh(const nova::import::AssimpUvMesh& source) {
    if (!window_) {
        if (error_.isEmpty())
            error_ = QStringLiteral("The Vulkan viewport is not initialized.");
        return;
    }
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
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_PreTransformVertices | aiProcess_ValidateDataStructure);
    if (!scene || !scene->mRootNode || scene->mNumMeshes == 0) {
        error_ = QString::fromStdString(importer.GetErrorString());
        return false;
    }

    // Flatten all scene meshes into one indexed input first. Running xatlas once
    // prevents separate source meshes from each occupying and overlapping the 0–1 tile.
    std::vector<nova::uv::Vec3> positions;
    std::vector<std::uint32_t> indices;
    for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        const aiMesh* source = scene->mMeshes[meshIndex];
        if (!source || source->mNumVertices == 0 || source->mVertices == nullptr) {
            error_ = QStringLiteral("The scene contains an empty or invalid mesh.");
            return false;
        }
        if (positions.size() + source->mNumVertices >
            static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
            error_ = QStringLiteral("The imported scene is too large for 32-bit mesh indices.");
            return false;
        }
        const auto vertexOffset = static_cast<std::uint32_t>(positions.size());
        positions.reserve(positions.size() + source->mNumVertices);
        for (unsigned int i = 0; i < source->mNumVertices; ++i) {
            const auto& p = source->mVertices[i];
            positions.push_back({p.x, p.y, p.z});
        }
        for (unsigned int faceIndex = 0; faceIndex < source->mNumFaces; ++faceIndex) {
            const aiFace& face = source->mFaces[faceIndex];
            if (face.mNumIndices != 3 || face.mIndices == nullptr) {
                error_ = QStringLiteral("Mesh %1 contains a non-triangle face. Enable triangulation.")
                    .arg(meshIndex);
                return false;
            }
            for (unsigned int corner = 0; corner < 3; ++corner) {
                if (face.mIndices[corner] >= source->mNumVertices) {
                    error_ = QStringLiteral("Mesh %1 contains an invalid face index.").arg(meshIndex);
                    return false;
                }
                indices.push_back(vertexOffset + face.mIndices[corner]);
            }
        }
    }

    auto unwrap = nova::uv::unwrap_with_xatlas(positions, indices, options);
    if (!unwrap.success) {
        error_ = QStringLiteral("Automatic UV generation failed: %1")
            .arg(QString::fromStdString(unwrap.error));
        return false;
    }

    nova::import::AssimpUvMesh combined;
    combined.positions = std::move(positions);
    combined.source_vertex_indices = std::move(unwrap.mesh.source_vertex_indices);
    combined.uvs = std::move(unwrap.mesh.uvs);
    combined.indices = std::move(unwrap.mesh.indices);
    combined.atlas_width = unwrap.mesh.atlas_width;
    combined.atlas_height = unwrap.mesh.atlas_height;
    combined.chart_count = unwrap.mesh.chart_count;

    setMesh(combined);
    if (!error_.isEmpty()) return false;
    if (generatedMesh) *generatedMesh = std::move(combined);
    return true;
}
#endif
} // namespace nova::ui

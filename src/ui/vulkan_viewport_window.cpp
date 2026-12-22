#include "vulkan_viewport_window.h"

#include <QVulkanDeviceFunctions>
#include <QVulkanFunctions>
#include <QVulkanInstance>
#include <QVulkanWindowRenderer>
#include <QFile>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QVector4D>
#include <algorithm>
#include <array>
#include <cstddef>
#include <QDebug>
#include <cmath>
#include <cstring>
#include <limits>

namespace nova::ui {
namespace {
constexpr float kPi = 3.14159265358979323846F;
constexpr float radians(float degrees) { return degrees * kPi / 180.0F; }

struct PushConstants {
    alignas(16) float mvp[16]{};
    alignas(16) float color[4]{};
};
static_assert(sizeof(PushConstants) == 80);

struct GpuBuffer {
    VkBuffer buffer{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    bool coherent{false};
};

QByteArray loadShaderBytes(const QString& fileName) {
#ifdef NOVA_SHADER_DIR
    QFile file(QString::fromUtf8(NOVA_SHADER_DIR) + QLatin1Char('/') + fileName);
#else
    QFile file(fileName);
#endif
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("Nova Painter could not open shader: %s", qPrintable(file.fileName()));
        return {};
    }
    return file.readAll();
}

class ViewportRenderer final : public QVulkanWindowRenderer {
public:
    explicit ViewportRenderer(VulkanViewportWindow* window) : window_(window) {}

    void initResources() override {
        device_ = window_->device();
        device_functions_ = window_->vulkanInstance()->deviceFunctions(device_);
        vertex_shader_ = createShader(QStringLiteral("viewport.vert.spv"));
        fragment_shader_ = createShader(QStringLiteral("viewport.frag.spv"));
        if (vertex_shader_ == VK_NULL_HANDLE || fragment_shader_ == VK_NULL_HANDLE)
            return;

        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushRange.offset = 0;
        pushRange.size = sizeof(PushConstants);
        VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &pushRange;
        const VkResult result = device_functions_->vkCreatePipelineLayout(
            device_, &layoutInfo, nullptr, &pipeline_layout_);
        if (result != VK_SUCCESS) {
            qWarning("Nova Painter: failed to create Vulkan pipeline layout (%d).", result);
            pipeline_layout_ = VK_NULL_HANDLE;
        }
    }

    void initSwapChainResources() override {
        if (pipeline_layout_ == VK_NULL_HANDLE ||
            vertex_shader_ == VK_NULL_HANDLE || fragment_shader_ == VK_NULL_HANDLE) return;
        createPipeline();
    }

    void releaseSwapChainResources() override {
        if (pipeline_ != VK_NULL_HANDLE) {
            device_functions_->vkDestroyPipeline(device_, pipeline_, nullptr);
            pipeline_ = VK_NULL_HANDLE;
        }
    }

    void releaseResources() override {
        if (device_ == VK_NULL_HANDLE || device_functions_ == nullptr) return;
        device_functions_->vkDeviceWaitIdle(device_);
        releaseBuffer(vertex_buffer_);
        releaseBuffer(index_buffer_);
        releaseSwapChainResources();
        if (pipeline_layout_ != VK_NULL_HANDLE)
            device_functions_->vkDestroyPipelineLayout(device_, pipeline_layout_, nullptr);
        if (vertex_shader_ != VK_NULL_HANDLE)
            device_functions_->vkDestroyShaderModule(device_, vertex_shader_, nullptr);
        if (fragment_shader_ != VK_NULL_HANDLE)
            device_functions_->vkDestroyShaderModule(device_, fragment_shader_, nullptr);
        pipeline_layout_ = VK_NULL_HANDLE;
        vertex_shader_ = VK_NULL_HANDLE;
        fragment_shader_ = VK_NULL_HANDLE;
        device_ = VK_NULL_HANDLE;
        device_functions_ = nullptr;
    }

    void startNextFrame() override {
        ViewportMeshData updated;
        if (window_->meshForRevision(uploaded_revision_, updated))
            uploadMesh(updated);

        const QSize size = window_->swapChainImageSize();
        VkClearValue clearValues[2]{};
        clearValues[0].color = {{0.105F, 0.115F, 0.13F, 1.0F}};
        clearValues[1].depthStencil = {1.0F, 0};

        VkRenderPassBeginInfo renderBegin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        renderBegin.renderPass = window_->defaultRenderPass();
        renderBegin.framebuffer = window_->currentFramebuffer();
        renderBegin.renderArea.extent = {static_cast<std::uint32_t>(size.width()),
                                         static_cast<std::uint32_t>(size.height())};
        renderBegin.clearValueCount = 2;
        renderBegin.pClearValues = clearValues;

        VkCommandBuffer commandBuffer = window_->currentCommandBuffer();
        device_functions_->vkCmdBeginRenderPass(commandBuffer, &renderBegin,
                                                  VK_SUBPASS_CONTENTS_INLINE);

        if (pipeline_ != VK_NULL_HANDLE && vertex_buffer_.buffer != VK_NULL_HANDLE &&
            index_buffer_.buffer != VK_NULL_HANDLE && index_count_ > 0) {
            VkViewport viewport{};
            viewport.width = static_cast<float>(size.width());
            viewport.height = static_cast<float>(size.height());
            viewport.minDepth = 0.0F;
            viewport.maxDepth = 1.0F;
            VkRect2D scissor{{0, 0}, {static_cast<std::uint32_t>(size.width()),
                                      static_cast<std::uint32_t>(size.height())}};
            device_functions_->vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            device_functions_->vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
            device_functions_->vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                                   pipeline_);
            const VkDeviceSize offset = 0;
            device_functions_->vkCmdBindVertexBuffers(commandBuffer, 0, 1,
                                                        &vertex_buffer_.buffer, &offset);
            device_functions_->vkCmdBindIndexBuffer(commandBuffer, index_buffer_.buffer, 0,
                                                       VK_INDEX_TYPE_UINT32);
            PushConstants push{};
            const QMatrix4x4 mvp = window_->viewProjectionMatrix();
            std::memcpy(push.mvp, mvp.constData(), sizeof(push.mvp));
            push.color[0] = 0.63F; push.color[1] = 0.70F;
            push.color[2] = 0.78F; push.color[3] = 1.0F;
            device_functions_->vkCmdPushConstants(commandBuffer, pipeline_layout_,
                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                0, sizeof(PushConstants), &push);
            device_functions_->vkCmdDrawIndexed(commandBuffer, index_count_, 1, 0, 0, 0);

            const std::int64_t selected = window_->selectedTriangle();
            if (selected >= 0 && static_cast<std::uint64_t>(selected) * 3ULL + 2ULL < index_count_) {
                push.color[0] = 1.0F; push.color[1] = 0.48F;
                push.color[2] = 0.08F; push.color[3] = 1.0F;
                device_functions_->vkCmdPushConstants(commandBuffer, pipeline_layout_,
                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                    0, sizeof(PushConstants), &push);
                device_functions_->vkCmdDrawIndexed(commandBuffer, 3, 1,
                    static_cast<std::uint32_t>(selected * 3), 0, 0);
            }
        }

        device_functions_->vkCmdEndRenderPass(commandBuffer);
        window_->frameReady();
    }

private:
    VulkanViewportWindow* window_{};
    VkDevice device_{VK_NULL_HANDLE};
    QVulkanDeviceFunctions* device_functions_{};
    VkShaderModule vertex_shader_{VK_NULL_HANDLE};
    VkShaderModule fragment_shader_{VK_NULL_HANDLE};
    VkPipelineLayout pipeline_layout_{VK_NULL_HANDLE};
    VkPipeline pipeline_{VK_NULL_HANDLE};
    GpuBuffer vertex_buffer_;
    GpuBuffer index_buffer_;
    std::uint32_t index_count_{0};
    std::uint64_t uploaded_revision_{0};

    VkShaderModule createShader(const QString& name) {
        const QByteArray bytes = loadShaderBytes(name);
        if (bytes.isEmpty() || bytes.size() % 4 != 0) {
            qWarning("Nova Painter: invalid SPIR-V shader file: %s", qPrintable(name));
            return VK_NULL_HANDLE;
        }
        std::vector<std::uint32_t> code(static_cast<std::size_t>(bytes.size()) / 4U);
        std::memcpy(code.data(), bytes.constData(), static_cast<std::size_t>(bytes.size()));
        VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        info.codeSize = static_cast<std::size_t>(bytes.size());
        info.pCode = code.data();
        VkShaderModule module = VK_NULL_HANDLE;
        if (device_functions_->vkCreateShaderModule(device_, &info, nullptr, &module) != VK_SUCCESS)
            return VK_NULL_HANDLE;
        return module;
    }

    bool createPipeline() {
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertex_shader_;
        stages[0].pName = "main";
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragment_shader_;
        stages[1].pName = "main";

        VkVertexInputBindingDescription binding{0, sizeof(ViewportVertex),
                                                  VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription attributes[2]{};
        attributes[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
                         static_cast<std::uint32_t>(offsetof(ViewportVertex, position))};
        attributes[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT,
                         static_cast<std::uint32_t>(offsetof(ViewportVertex, normal))};
        VkPipelineVertexInputStateCreateInfo vertexInput{
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &binding;
        vertexInput.vertexAttributeDescriptionCount = 2;
        vertexInput.pVertexAttributeDescriptions = attributes;

        VkPipelineInputAssemblyStateCreateInfo assembly{
            VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo viewport{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.viewportCount = 1;
        viewport.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo raster{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth = 1.0F;

        VkPipelineMultisampleStateCreateInfo multisample{
            VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        multisample.rasterizationSamples = window_->sampleCountFlagBits();

        VkPipelineDepthStencilStateCreateInfo depth{
            VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        depth.depthTestEnable = VK_TRUE;
        depth.depthWriteEnable = VK_TRUE;
        depth.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo blend{
            VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        blend.attachmentCount = 1;
        blend.pAttachments = &blendAttachment;

        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamic{
            VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = 2;
        dynamic.pDynamicStates = dynamicStates;

        VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        info.stageCount = 2;
        info.pStages = stages;
        info.pVertexInputState = &vertexInput;
        info.pInputAssemblyState = &assembly;
        info.pViewportState = &viewport;
        info.pRasterizationState = &raster;
        info.pMultisampleState = &multisample;
        info.pDepthStencilState = &depth;
        info.pColorBlendState = &blend;
        info.pDynamicState = &dynamic;
        info.layout = pipeline_layout_;
        info.renderPass = window_->defaultRenderPass();
        info.subpass = 0;
        info.basePipelineIndex = -1;
        const VkResult result = device_functions_->vkCreateGraphicsPipelines(
            device_, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline_);
        if (result != VK_SUCCESS) {
            qWarning("Nova Painter: Vulkan graphics pipeline creation failed (%d).", result);
            pipeline_ = VK_NULL_HANDLE;
            return false;
        }
        return true;
    }

    std::uint32_t findHostMemoryType(std::uint32_t typeBits, bool& coherent) const {
        VkPhysicalDeviceMemoryProperties properties{};
        window_->vulkanInstance()->functions()->vkGetPhysicalDeviceMemoryProperties(
            window_->physicalDevice(), &properties);
        std::uint32_t fallback = UINT32_MAX;
        for (std::uint32_t i = 0; i < properties.memoryTypeCount; ++i) {
            if ((typeBits & (1U << i)) == 0) continue;
            const auto flags = properties.memoryTypes[i].propertyFlags;
            if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) == 0) continue;
            if ((flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0) {
                coherent = true;
                return i;
            }
            if (fallback == UINT32_MAX) fallback = i;
        }
        coherent = false;
        return fallback;
    }

    bool createHostBuffer(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                          GpuBuffer& output) {
        VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (device_functions_->vkCreateBuffer(device_, &bufferInfo, nullptr,
                                               &output.buffer) != VK_SUCCESS) return false;
        VkMemoryRequirements requirements{};
        device_functions_->vkGetBufferMemoryRequirements(device_, output.buffer, &requirements);
        const std::uint32_t memoryType = findHostMemoryType(requirements.memoryTypeBits,
                                                             output.coherent);
        if (memoryType == UINT32_MAX) { releaseBuffer(output); return false; }
        VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        allocation.allocationSize = requirements.size;
        allocation.memoryTypeIndex = memoryType;
        if (device_functions_->vkAllocateMemory(device_, &allocation, nullptr,
                                                 &output.memory) != VK_SUCCESS) {
            releaseBuffer(output); return false;
        }
        if (device_functions_->vkBindBufferMemory(device_, output.buffer, output.memory, 0)
            != VK_SUCCESS) { releaseBuffer(output); return false; }
        void* mapped = nullptr;
        if (device_functions_->vkMapMemory(device_, output.memory, 0, requirements.size, 0,
                                            &mapped) != VK_SUCCESS) {
            releaseBuffer(output); return false;
        }
        std::memcpy(mapped, data, static_cast<std::size_t>(size));
        if (!output.coherent) {
            VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
            range.memory = output.memory;
            range.offset = 0;
            range.size = VK_WHOLE_SIZE;
            device_functions_->vkFlushMappedMemoryRanges(device_, 1, &range);
        }
        device_functions_->vkUnmapMemory(device_, output.memory);
        return true;
    }

    void releaseBuffer(GpuBuffer& buffer) {
        if (device_functions_ == nullptr || device_ == VK_NULL_HANDLE) return;
        if (buffer.buffer != VK_NULL_HANDLE)
            device_functions_->vkDestroyBuffer(device_, buffer.buffer, nullptr);
        if (buffer.memory != VK_NULL_HANDLE)
            device_functions_->vkFreeMemory(device_, buffer.memory, nullptr);
        buffer = {};
    }

    void uploadMesh(const ViewportMeshData& mesh) {
        if (device_ == VK_NULL_HANDLE || mesh.vertices.empty() || mesh.indices.empty()) {
            if (device_ != VK_NULL_HANDLE) {
                device_functions_->vkDeviceWaitIdle(device_);
                releaseBuffer(vertex_buffer_);
                releaseBuffer(index_buffer_);
            }
            index_count_ = 0;
            uploaded_revision_ = mesh.revision;
            return;
        }
        GpuBuffer newVertices, newIndices;
        const VkDeviceSize vertexBytes = mesh.vertices.size() * sizeof(ViewportVertex);
        const VkDeviceSize indexBytes = mesh.indices.size() * sizeof(std::uint32_t);
        if (!createHostBuffer(mesh.vertices.data(), vertexBytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                              newVertices) ||
            !createHostBuffer(mesh.indices.data(), indexBytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                              newIndices)) {
            releaseBuffer(newVertices);
            releaseBuffer(newIndices);
            qWarning("Nova Painter: could not upload mesh buffers to Vulkan.");
            return;
        }
        device_functions_->vkDeviceWaitIdle(device_);
        releaseBuffer(vertex_buffer_);
        releaseBuffer(index_buffer_);
        vertex_buffer_ = newVertices;
        index_buffer_ = newIndices;
        index_count_ = static_cast<std::uint32_t>(mesh.indices.size());
        uploaded_revision_ = mesh.revision;
    }
};

float intersectRayTriangle(const QVector3D& origin, const QVector3D& direction,
                           const QVector3D& a, const QVector3D& b, const QVector3D& c) {
    constexpr float epsilon = 1.0e-7F;
    const QVector3D edge1 = b - a;
    const QVector3D edge2 = c - a;
    const QVector3D p = QVector3D::crossProduct(direction, edge2);
    const float determinant = QVector3D::dotProduct(edge1, p);
    if (std::abs(determinant) < epsilon) return -1.0F;
    const float inverse = 1.0F / determinant;
    const QVector3D t = origin - a;
    const float u = QVector3D::dotProduct(t, p) * inverse;
    if (u < 0.0F || u > 1.0F) return -1.0F;
    const QVector3D q = QVector3D::crossProduct(t, edge1);
    const float v = QVector3D::dotProduct(direction, q) * inverse;
    if (v < 0.0F || u + v > 1.0F) return -1.0F;
    const float distance = QVector3D::dotProduct(edge2, q) * inverse;
    return distance > epsilon ? distance : -1.0F;
}
} // namespace

VulkanViewportWindow::VulkanViewportWindow(QWindow* parent) : QVulkanWindow(parent) {
    setFlags(QVulkanWindow::PersistentResources);
}

QVulkanWindowRenderer* VulkanViewportWindow::createRenderer() {
    return new ViewportRenderer(this);
}

void VulkanViewportWindow::setMesh(ViewportMeshData mesh) {
    std::lock_guard<std::mutex> lock(mesh_mutex_);
    mesh.revision = mesh_.revision + 1;
    mesh.selected_triangle = -1;
    mesh_ = std::move(mesh);
    requestUpdate();
}

bool VulkanViewportWindow::meshForRevision(std::uint64_t lastRevision,
                                           ViewportMeshData& output) const {
    std::lock_guard<std::mutex> lock(mesh_mutex_);
    if (mesh_.revision == lastRevision) return false;
    output = mesh_;
    return true;
}

std::int64_t VulkanViewportWindow::selectedTriangle() const {
    std::lock_guard<std::mutex> lock(mesh_mutex_);
    return mesh_.selected_triangle;
}

void VulkanViewportWindow::setSelectedTriangle(std::int64_t triangle) {
    {
        std::lock_guard<std::mutex> lock(mesh_mutex_);
        if (triangle < 0 || static_cast<std::uint64_t>(triangle) * 3ULL + 2ULL >= mesh_.indices.size())
            triangle = -1;
        mesh_.selected_triangle = triangle;
    }
    requestUpdate();
}

QVector3D VulkanViewportWindow::cameraPosition() const {
    const float yaw = radians(yaw_degrees_);
    const float pitch = radians(pitch_degrees_);
    const float horizontal = distance_ * std::cos(pitch);
    return target_ + QVector3D(horizontal * std::sin(yaw),
                               distance_ * std::sin(pitch),
                               horizontal * std::cos(yaw));
}

QMatrix4x4 VulkanViewportWindow::viewProjectionMatrix() {
    QMatrix4x4 view;
    view.lookAt(cameraPosition(), target_, QVector3D(0.0F, 1.0F, 0.0F));
    QMatrix4x4 projection;
    const float aspect = height() > 0 ? static_cast<float>(width()) / height() : 1.0F;
    projection.perspective(45.0F, aspect, 0.01F, 100000.0F);
    return clipCorrectionMatrix() * projection * view;
}

void VulkanViewportWindow::fitToView() {
    ViewportMeshData mesh;
    if (!meshForRevision(std::numeric_limits<std::uint64_t>::max(), mesh)) {
        std::lock_guard<std::mutex> lock(mesh_mutex_);
        mesh = mesh_;
    }
    if (mesh.vertices.empty()) {
        target_ = {};
        distance_ = 4.0F;
    } else {
        QVector3D minimum(mesh.vertices.front().position[0], mesh.vertices.front().position[1],
                          mesh.vertices.front().position[2]);
        QVector3D maximum = minimum;
        for (const auto& vertex : mesh.vertices) {
            const QVector3D p(vertex.position[0], vertex.position[1], vertex.position[2]);
            minimum.setX(std::min(minimum.x(), p.x()));
            minimum.setY(std::min(minimum.y(), p.y()));
            minimum.setZ(std::min(minimum.z(), p.z()));
            maximum.setX(std::max(maximum.x(), p.x()));
            maximum.setY(std::max(maximum.y(), p.y()));
            maximum.setZ(std::max(maximum.z(), p.z()));
        }
        target_ = (minimum + maximum) * 0.5F;
        const float radius = (maximum - minimum).length() * 0.5F;
        distance_ = std::clamp(radius * 2.8F, 0.1F, 100000.0F);
    }
    requestUpdate();
}

void VulkanViewportWindow::panByPixels(const QPoint& delta) {
    const QVector3D direction = (target_ - cameraPosition()).normalized();
    const QVector3D right = QVector3D::crossProduct(direction, QVector3D(0, 1, 0)).normalized();
    const QVector3D up = QVector3D::crossProduct(right, direction).normalized();
    const float scale = distance_ * 0.0025F;
    target_ += right * (-static_cast<float>(delta.x()) * scale);
    target_ += up * (static_cast<float>(delta.y()) * scale);
    requestUpdate();
}

void VulkanViewportWindow::mousePressEvent(QMouseEvent* event) {
    last_mouse_ = event->position().toPoint();
    press_mouse_ = last_mouse_;
    if (event->button() == Qt::RightButton) orbiting_ = true;
    if (event->button() == Qt::MiddleButton) panning_ = true;
    if (event->button() == Qt::LeftButton) left_pressed_ = true;
    if (orbiting_ || panning_) setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void VulkanViewportWindow::mouseMoveEvent(QMouseEvent* event) {
    const QPoint now = event->position().toPoint();
    const QPoint delta = now - last_mouse_;
    last_mouse_ = now;
    if (orbiting_) {
        yaw_degrees_ += static_cast<float>(delta.x()) * 0.45F;
        pitch_degrees_ = std::clamp(pitch_degrees_ - static_cast<float>(delta.y()) * 0.45F,
                                    -88.0F, 88.0F);
        requestUpdate();
    } else if (panning_) {
        panByPixels(delta);
    }
    event->accept();
}

void VulkanViewportWindow::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton) orbiting_ = false;
    if (event->button() == Qt::MiddleButton) panning_ = false;
    if (event->button() == Qt::LeftButton && left_pressed_) {
        left_pressed_ = false;
        if ((event->position().toPoint() - press_mouse_).manhattanLength() < 5)
            pickTriangle(event->position());
    }
    if (!orbiting_ && !panning_) unsetCursor();
    event->accept();
}

void VulkanViewportWindow::wheelEvent(QWheelEvent* event) {
    const float factor = event->angleDelta().y() > 0 ? 0.88F : 1.0F / 0.88F;
    distance_ = std::clamp(distance_ * factor, 0.05F, 100000.0F);
    requestUpdate();
    event->accept();
}

void VulkanViewportWindow::pickTriangle(const QPointF& position) {
    ViewportMeshData mesh;
    {
        std::lock_guard<std::mutex> lock(mesh_mutex_);
        mesh = mesh_;
    }
    if (mesh.vertices.empty() || mesh.indices.size() < 3 || width() <= 0 || height() <= 0)
        return;

    bool invertible = false;
    const QMatrix4x4 inverse = viewProjectionMatrix().inverted(&invertible);
    if (!invertible) return;
    const float ndcX = 2.0F * static_cast<float>(position.x()) / width() - 1.0F;
    const float ndcY = 2.0F * static_cast<float>(position.y()) / height() - 1.0F;
    const QVector4D near4 = inverse * QVector4D(ndcX, ndcY, 0.0F, 1.0F);
    const QVector4D far4 = inverse * QVector4D(ndcX, ndcY, 1.0F, 1.0F);
    if (std::abs(near4.w()) < 1.0e-7F || std::abs(far4.w()) < 1.0e-7F) return;
    const QVector3D origin = near4.toVector3DAffine();
    const QVector3D direction = (far4.toVector3DAffine() - origin).normalized();

    float closest = std::numeric_limits<float>::max();
    std::int64_t selected = -1;
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const auto ia = mesh.indices[i], ib = mesh.indices[i + 1], ic = mesh.indices[i + 2];
        if (ia >= mesh.vertices.size() || ib >= mesh.vertices.size() || ic >= mesh.vertices.size())
            continue;
        const auto point = [&mesh](std::uint32_t index) {
            const auto& v = mesh.vertices[index];
            return QVector3D(v.position[0], v.position[1], v.position[2]);
        };
        const float hit = intersectRayTriangle(origin, direction, point(ia), point(ib), point(ic));
        if (hit > 0.0F && hit < closest) {
            closest = hit;
            selected = static_cast<std::int64_t>(i / 3);
        }
    }
    if (selected >= 0) {
        setSelectedTriangle(selected);
        emit triangleSelected(static_cast<quint32>(selected));
    }
}

} // namespace nova::ui

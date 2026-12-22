#pragma once

#include <QVulkanWindow>
#include <QVulkanWindowRenderer>
#include <QPoint>
#include <QMutex>
#include <vector>
#include <cstdint>

namespace nova::import { struct ModelData; }

class VulkanViewport final : public QVulkanWindow
{
public:
    VulkanViewport();
    void setModel(const nova::import::ModelData& model);
    void setMaterial(float metallic, float roughness) noexcept;
    bool copyModel(std::vector<float>& vertices, std::vector<std::uint32_t>& indices,
                   std::uint64_t& revision) const;

    float yaw() const noexcept { return m_yaw; }
    float pitch() const noexcept { return m_pitch; }
    float zoom() const noexcept { return m_zoom; }
    float panX() const noexcept { return m_panX; }
    float panY() const noexcept { return m_panY; }
    float metallic() const noexcept { return m_metallic; }
    float roughness() const noexcept { return m_roughness; }

protected:
    QVulkanWindowRenderer *createRenderer() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QPoint m_lastMouse;
    bool m_dragging = false;
    float m_yaw = 0.65f;
    float m_pitch = -0.42f;
    float m_zoom = 1.0f;
    float m_panX = 0.0f;
    float m_panY = 0.0f;
    float m_metallic = 0.0f;
    float m_roughness = 0.5f;
    mutable QMutex m_modelMutex;
    std::vector<float> m_vertices;
    std::vector<std::uint32_t> m_indices;
    std::uint64_t m_modelRevision = 0;
};

class VulkanViewportRenderer final : public QVulkanWindowRenderer
{
public:
    explicit VulkanViewportRenderer(VulkanViewport *window);
    ~VulkanViewportRenderer() override;
    void initResources() override;
    void initSwapChainResources() override;
    void releaseSwapChainResources() override;
    void releaseResources() override;
    void startNextFrame() override;

private:
    bool createPipeline();
    bool createBuffer(VkBufferUsageFlags usage, VkDeviceSize size,
                      VkBuffer& buffer, VkDeviceMemory& memory);
    void destroyBuffer(VkBuffer& buffer, VkDeviceMemory& memory);
    void updateModelBuffers();
    void destroyPipeline();

    VulkanViewport *m_window = nullptr;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_pipeline = VK_NULL_HANDLE;
    VkBuffer m_vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_vertexMemory = VK_NULL_HANDLE;
    VkBuffer m_indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_indexMemory = VK_NULL_HANDLE;
    std::uint32_t m_indexCount = 0;
    std::uint64_t m_uploadedRevision = 0;
};

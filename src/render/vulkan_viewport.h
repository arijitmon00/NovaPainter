#pragma once

#include <QVulkanWindow>
#include <QVulkanWindowRenderer>
#include <QPoint>

class VulkanViewport final : public QVulkanWindow
{
public:
    VulkanViewport();

    float yaw() const noexcept { return m_yaw; }
    float pitch() const noexcept { return m_pitch; }
    float zoom() const noexcept { return m_zoom; }\n    float panX() const noexcept { return m_panX; }\n    float panY() const noexcept { return m_panY; }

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
    float m_zoom = 1.0f;\n    float m_panX = 0.0f;\n    float m_panY = 0.0f;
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
    void destroyPipeline();

    VulkanViewport *m_window = nullptr;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_pipeline = VK_NULL_HANDLE;
};

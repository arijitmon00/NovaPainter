#pragma once

#include <QVulkanWindow>
#include <QVulkanWindowRenderer>

class VulkanViewport final : public QVulkanWindow
{
public:
    VulkanViewport();

protected:
    QVulkanWindowRenderer *createRenderer() override;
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
    float m_angle = 0.0f;
};

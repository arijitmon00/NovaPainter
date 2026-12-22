#include "vulkan_viewport.h"

#include <QColor>
#include <QVulkanInstance>

VulkanViewport::VulkanViewport()
{
    setPreferredColorFormats({VK_FORMAT_B8G8R8A8_UNORM,
                              VK_FORMAT_R8G8B8A8_UNORM});
}

QVulkanWindowRenderer *VulkanViewport::createRenderer()
{
    return new VulkanViewportRenderer(this);
}

VulkanViewportRenderer::VulkanViewportRenderer(VulkanViewport *window)
    : m_window(window)
{
}

void VulkanViewportRenderer::startNextFrame()
{
    VkClearValue clearValues[2]{};
    clearValues[0].color.float32[0] = 0.075f;
    clearValues[0].color.float32[1] = 0.090f;
    clearValues[0].color.float32[2] = 0.115f;
    clearValues[0].color.float32[3] = 1.0f;
    clearValues[1].depthStencil.depth = 1.0f;
    clearValues[1].depthStencil.stencil = 0;

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_window->defaultRenderPass();
    renderPassInfo.framebuffer = m_window->currentFramebuffer();
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = {
        static_cast<uint32_t>(m_window->swapChainImageSize().width()),
        static_cast<uint32_t>(m_window->swapChainImageSize().height())};
    renderPassInfo.clearValueCount = 2;
    renderPassInfo.pClearValues = clearValues;

    VkCommandBuffer commandBuffer = m_window->currentCommandBuffer();
    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdEndRenderPass(commandBuffer);

    m_window->frameReady();
    m_window->requestUpdate();
}

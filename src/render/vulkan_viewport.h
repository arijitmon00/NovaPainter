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

    void startNextFrame() override;

private:
    VulkanViewport *m_window;
};

#pragma once
#include "uv_editor_widget.h"
#include "vulkan_viewport_widget.h"
#include <QObject>

namespace nova::ui {
inline void connect_uv_and_viewport(UvEditorWidget* uvEditor,
                                    VulkanViewportWidget* viewport) {
    if (!uvEditor || !viewport) return;
    QObject::connect(uvEditor, &UvEditorWidget::triangleSelected,
                     viewport, &VulkanViewportWidget::setSelectedTriangle);
    QObject::connect(viewport, &VulkanViewportWidget::triangleSelected,
                     uvEditor, &UvEditorWidget::setSelectedTriangle);
}
} // namespace nova::ui

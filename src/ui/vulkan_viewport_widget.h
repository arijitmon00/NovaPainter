#pragma once
#include "vulkan_viewport_window.h"
#include "../import/assimp_uv_import.h"
#include <QVulkanInstance>
#include <QWidget>
#include <QString>

namespace nova::ui {
class VulkanViewportWidget final : public QWidget {
    Q_OBJECT
public:
    explicit VulkanViewportWidget(QWidget* parent = nullptr);
    ~VulkanViewportWidget() override;
    bool isVulkanAvailable() const noexcept;
    QString errorString() const;
    void setMesh(const nova::import::AssimpUvMesh& mesh);
    void setSelectedTriangle(quint32 triangleIndex);
    void fitToView();

#ifdef NOVA_WITH_ASSIMP
    bool loadModelFile(const QString& filePath,
                       nova::import::AssimpUvMesh* generatedMesh = nullptr,
                       const nova::uv::UnwrapOptions& options = {});
#endif

signals:
    void triangleSelected(quint32 triangleIndex);

private:
    QVulkanInstance instance_;
    VulkanViewportWindow* window_{nullptr};
    QWidget* container_{nullptr};
    QString error_;
};
} // namespace nova::ui

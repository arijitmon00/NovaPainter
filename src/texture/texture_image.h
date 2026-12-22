#pragma once

#include <QImage>
#include <QString>
#include <QByteArray>
#include <cstdint>

namespace nova::texture {

struct TextureImage {
    QImage image;
    QByteArray rgba8;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    QString sourcePath;

    bool valid() const noexcept {
        return !image.isNull() && width > 0 && height > 0 &&
               rgba8.size() == static_cast<qsizetype>(width) * height * 4;
    }
};

// Loads a 2D image into a predictable, tightly packed RGBA8 CPU representation.
// Vulkan upload and sampler creation are handled by the renderer in a later step.
struct TextureLoadResult {
    bool success = false;
    QString error;
    TextureImage texture;
};

TextureLoadResult loadTextureImage(const QString& path, std::uint32_t maxDimension = 8192);

} // namespace nova::texture

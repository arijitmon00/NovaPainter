#include "texture_image.h"

#include <QFileInfo>
#include <QImageReader>
#include <algorithm>

namespace nova::texture {

TextureLoadResult loadTextureImage(const QString& path, std::uint32_t maxDimension)
{
    TextureLoadResult result;
    if (path.trimmed().isEmpty()) {
        result.error = QStringLiteral("No texture file was selected.");
        return result;
    }
    if (maxDimension == 0 || maxDimension > 8192) {
        result.error = QStringLiteral("Texture limit must be between 1 and 8192 pixels.");
        return result;
    }

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize sourceSize = reader.size();
    if (sourceSize.isValid() &&
        (sourceSize.width() > 32768 || sourceSize.height() > 32768)) {
        result.error = QStringLiteral("Source image dimensions exceed the 32768-pixel safety limit.");
        return result;
    }

    QImage image = reader.read();
    if (image.isNull()) {
        result.error = reader.errorString().isEmpty()
            ? QStringLiteral("Qt could not decode this image.")
            : reader.errorString();
        return result;
    }
    if (image.width() > static_cast<int>(maxDimension) ||
        image.height() > static_cast<int>(maxDimension)) {
        image = image.scaled(static_cast<int>(maxDimension),
                             static_cast<int>(maxDimension),
                             Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    image = image.convertToFormat(QImage::Format_RGBA8888);
    if (image.isNull()) {
        result.error = QStringLiteral("Could not convert the image to RGBA8.");
        return result;
    }

    TextureImage texture;
    texture.image = image;
    texture.width = static_cast<std::uint32_t>(image.width());
    texture.height = static_cast<std::uint32_t>(image.height());
    texture.sourcePath = QFileInfo(path).absoluteFilePath();
    texture.rgba8.resize(static_cast<qsizetype>(texture.width) * texture.height * 4);

    // Copy row-by-row so QImage's possible row padding is not copied to the GPU payload.
    const qsizetype rowBytes = static_cast<qsizetype>(texture.width) * 4;
    for (std::uint32_t y = 0; y < texture.height; ++y) {
        const auto* source = image.constScanLine(static_cast<int>(y));
        auto* destination = texture.rgba8.data() + static_cast<qsizetype>(y) * rowBytes;
        std::copy_n(reinterpret_cast<const char*>(source), rowBytes, destination);
    }

    if (!texture.valid()) {
        result.error = QStringLiteral("Texture conversion produced an invalid RGBA8 buffer.");
        return result;
    }
    result.texture = std::move(texture);
    result.success = true;
    return result;
}

} // namespace nova::texture

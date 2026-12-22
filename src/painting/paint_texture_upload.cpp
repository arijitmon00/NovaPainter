#include "paint_texture_upload.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace nova::painting {
namespace {
std::uint8_t to_byte(float value) {
    const float clamped = std::clamp(value, 0.0F, 1.0F);
    return static_cast<std::uint8_t>(std::lround(clamped * 255.0F));
}
}

bool PaintTextureUpload::valid() const noexcept {
    if (width == 0 || height == 0) return false;
    const auto pixels = static_cast<std::uint64_t>(width) * height;
    return pixels <= std::numeric_limits<std::size_t>::max() / 4U &&
           rgba8.size() == static_cast<std::size_t>(pixels * 4U);
}

bool make_texture_upload(const PaintCanvas& canvas,
                         PaintTextureUpload& output,
                         std::string* error) {
    const auto fail = [error](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (!canvas.valid()) return fail("Paint canvas is invalid.");
    const auto pixels = static_cast<std::uint64_t>(canvas.width) * canvas.height;
    if (pixels > std::numeric_limits<std::size_t>::max() / 4U)
        return fail("Paint canvas is too large for an RGBA8 upload.");

    PaintTextureUpload candidate;
    candidate.width = canvas.width;
    candidate.height = canvas.height;
    candidate.rgba8.resize(static_cast<std::size_t>(pixels * 4U));
    for (std::size_t i = 0; i < candidate.rgba8.size(); ++i) {
        const float value = canvas.rgba[i];
        if (!std::isfinite(value)) return fail("Paint canvas contains a non-finite channel.");
        candidate.rgba8[i] = to_byte(value);
    }
    output = std::move(candidate);
    if (error) error->clear();
    return true;
}

} // namespace nova::painting

#pragma once

#include "paint_canvas.h"
#include <cstdint>
#include <string>
#include <vector>

namespace nova::painting {

// CPU-side, tightly packed RGBA8 snapshot suitable for a Vulkan staging buffer.
// Rows are top-to-bottom and each pixel is RGBA in byte order.
struct PaintTextureUpload {
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::vector<std::uint8_t> rgba8;
    bool valid() const noexcept;
};

// Converts the float paint canvas into a deterministic RGBA8 upload snapshot.
// This function does not create Vulkan resources or submit GPU work.
bool make_texture_upload(const PaintCanvas& canvas,
                         PaintTextureUpload& output,
                         std::string* error = nullptr);

} // namespace nova::painting

#pragma once
#include "brush_stroke.h"
#include <cstdint>
#include <string>
#include <vector>
namespace nova::painting {
struct PaintColor { float r{0}; float g{0}; float b{0}; float a{1}; };
struct PaintCanvas {
 std::uint32_t width{0}, height{0};
 std::vector<float> rgba;
 bool valid() const noexcept;
};
struct PaintResult { bool success{false}; std::size_t pixels_touched{0}; std::string error; };
PaintResult apply_dab(PaintCanvas& canvas, const BrushDab& dab, PaintColor color);
PaintResult apply_stroke(PaintCanvas& canvas, const std::vector<BrushDab>& dabs, PaintColor color);
} // namespace nova::painting

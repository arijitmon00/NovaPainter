#pragma once
#include <cstddef>
#include <string>
#include <vector>
namespace nova::painting {
struct BrushSettings { float diameter{32.0F}; float spacing{0.15F}; float opacity{1.0F}; float flow{1.0F}; float hardness{0.8F}; };
struct StrokePoint { float x{0.0F}; float y{0.0F}; float pressure{1.0F}; float tilt_x{0.0F}; float tilt_y{0.0F}; };
struct BrushDab { float x{0.0F}; float y{0.0F}; float radius{0.0F}; float opacity{0.0F}; float flow{0.0F}; float hardness{0.0F}; float tilt_x{0.0F}; float tilt_y{0.0F}; };
struct StrokeResult { bool success{false}; std::vector<BrushDab> dabs; std::string error; };
// Coordinates use caller-selected paint-space units.
StrokeResult generate_dabs(const std::vector<StrokePoint>& points, const BrushSettings& settings, std::size_t max_dabs = 100000);
} // namespace nova::painting

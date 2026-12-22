#pragma once
#include <cstdint>
#include <vector>

namespace nova::ui {
struct ViewportVertex {
    float position[3]{};
    float normal[3]{};
};
struct ViewportMeshData {
    std::vector<ViewportVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::int64_t selected_triangle{-1};
    std::uint64_t revision{0};
};
} // namespace nova::ui

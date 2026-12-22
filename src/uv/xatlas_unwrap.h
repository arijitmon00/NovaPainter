#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace nova::uv {
struct Vec3 { float x{}, y{}, z{}; };
struct UnwrapOptions {
    std::uint32_t resolution{2048};
    std::uint32_t padding{4};
    float texels_per_unit{0.0F};
    bool rotate_charts{true};
};
struct UnwrappedMesh {
    std::vector<std::uint32_t> source_vertex_indices;
    std::vector<float> uvs;
    std::vector<std::uint32_t> indices;
    std::uint32_t atlas_width{}, atlas_height{}, chart_count{};
};
struct UnwrapResult {
    bool success{false};
    std::string error;
    UnwrappedMesh mesh;
};
UnwrapResult unwrap_with_xatlas(const std::vector<Vec3>& positions,
    const std::vector<std::uint32_t>& triangle_indices,
    const UnwrapOptions& options = {});
} // namespace nova::uv

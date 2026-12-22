#include "../src/uv/xatlas_unwrap.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    const std::vector<nova::uv::Vec3> positions{
        {0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}
    };
    const std::vector<std::uint32_t> indices{0, 1, 2, 2, 1, 3};
    nova::uv::UnwrapOptions options;
    options.resolution = 256;
    options.padding = 2;
    options.rotate_charts = true;

    const auto result = nova::uv::unwrap_with_xatlas(positions, indices, options);
    expect(result.success, "valid square mesh should unwrap");
    expect(result.mesh.indices.size() == indices.size(), "triangle index count should be preserved");
    expect(!result.mesh.source_vertex_indices.empty(), "output vertices should be present");
    expect(result.mesh.uvs.size() == result.mesh.source_vertex_indices.size() * 2U,
           "each generated vertex should have one UV pair");
    expect(result.mesh.chart_count > 0, "at least one chart should be generated");
    expect(result.mesh.atlas_width > 0 && result.mesh.atlas_height > 0,
           "atlas dimensions should be non-zero");

    for (const auto source : result.mesh.source_vertex_indices)
        expect(source < positions.size(), "source vertex mapping should be in range");
    for (const auto index : result.mesh.indices)
        expect(index < result.mesh.source_vertex_indices.size(), "output triangle index should be in range");
    for (const float uv : result.mesh.uvs)
        expect(std::isfinite(uv) && uv >= 0.0F && uv <= 1.0F,
               "normalized UV coordinate should be finite and within 0–1");

    const auto invalid = nova::uv::unwrap_with_xatlas(positions, {0, 1}, options);
    expect(!invalid.success && !invalid.error.empty(), "incomplete triangle input should fail cleanly");

    const auto badIndex = nova::uv::unwrap_with_xatlas(positions, {0, 1, 99}, options);
    expect(!badIndex.success, "out-of-range input index should fail cleanly");

    std::cout << "xatlas unwrap tests passed\n";
    return EXIT_SUCCESS;
}

#include "../src/uv/xatlas_unwrap.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    const std::vector<nova::uv::Vec3> positions{
        {0.0F, 0.0F, 0.0F},
        {1.0F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
        {1.0F, 1.0F, 0.0F}
    };
    const std::vector<std::uint32_t> indices{0, 1, 2, 2, 1, 3};
    nova::uv::UnwrapOptions options;
    options.resolution = 256;
    options.padding = 2;
    options.rotate_charts = true;

    const auto result = nova::uv::unwrap_with_xatlas(positions, indices, options);
    assert(result.success);
    assert(result.mesh.indices.size() == indices.size());
    assert(!result.mesh.source_vertex_indices.empty());
    assert(result.mesh.uvs.size() == result.mesh.source_vertex_indices.size() * 2U);
    assert(result.mesh.chart_count > 0);
    assert(result.mesh.atlas_width > 0 && result.mesh.atlas_height > 0);

    for (const auto source : result.mesh.source_vertex_indices)
        assert(source < positions.size());
    for (const auto index : result.mesh.indices)
        assert(index < result.mesh.source_vertex_indices.size());
    for (const float uv : result.mesh.uvs) {
        assert(std::isfinite(uv));
        assert(uv >= 0.0F && uv <= 1.0F);
    }

    auto invalid = nova::uv::unwrap_with_xatlas(positions, {0, 1}, options);
    assert(!invalid.success);
    assert(!invalid.error.empty());

    auto badIndex = nova::uv::unwrap_with_xatlas(positions, {0, 1, 99}, options);
    assert(!badIndex.success);

    std::cout << "xatlas unwrap tests passed\n";
    return 0;
}

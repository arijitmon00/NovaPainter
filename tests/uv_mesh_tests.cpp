#include "../src/uv/uv_mesh.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace nova::uv;

namespace {
bool close(float a, float b) { return std::abs(a - b) < 1.0e-5F; }

UvMesh sample_mesh() {
    return UvMesh({
        {{0.0F, 0.0F}, {0.4F, 0.0F}, {0.4F, 0.4F}},
        {{0.0F, 0.0F}, {0.4F, 0.4F}, {0.0F, 0.4F}},
        {{0.6F, 0.0F}, {0.8F, 0.0F}, {0.7F, 0.2F}}
    });
}
}

int main() {
    auto mesh = sample_mesh();
    assert(mesh.islands().size() == 2);
    assert(mesh.islands()[0].triangle_indices.size() == 2);
    assert(mesh.islands()[1].triangle_indices.size() == 1);

    const auto original = mesh.triangles()[0].a;
    mesh.translate_island(0, {0.1F, 0.2F});
    assert(close(mesh.triangles()[0].a.x, original.x + 0.1F));
    assert(close(mesh.triangles()[0].a.y, original.y + 0.2F));
    mesh.scale_island(0, 0.5F);
    mesh.rotate_island(0, 0.2F);

    auto empty = UvMesh({});
    assert(empty.islands().empty());
    assert(empty.pack());

    bool invalid_tolerance_thrown = false;
    try { mesh.rebuild_islands(-0.1F); }
    catch (const std::invalid_argument&) { invalid_tolerance_thrown = true; }
    assert(invalid_tolerance_thrown);

    bool invalid_scale_thrown = false;
    try { mesh.scale_island(0, 0.0F); }
    catch (const std::invalid_argument&) { invalid_scale_thrown = true; }
    assert(invalid_scale_thrown);

    bool invalid_index_thrown = false;
    try { mesh.translate_island(99, {1.0F, 1.0F}); }
    catch (const std::out_of_range&) { invalid_index_thrown = true; }
    assert(invalid_index_thrown);

    UvMesh overlapping({
        {{0.0F, 0.0F}, {0.5F, 0.0F}, {0.0F, 0.5F}},
        {{0.2F, 0.2F}, {0.7F, 0.2F}, {0.2F, 0.7F}}
    });
    assert(overlapping.find_aabb_overlaps().size() == 1);

    // A deliberately oversized island cannot fit. Failure must be atomic.
    UvMesh too_large({{{-1.0F, -1.0F}, {2.0F, -1.0F}, {-1.0F, 2.0F}}});
    const auto before = too_large.triangles()[0].a;
    assert(!too_large.pack(0.01F));
    assert(close(too_large.triangles()[0].a.x, before.x));
    assert(close(too_large.triangles()[0].a.y, before.y));

    assert(mesh.pack(0.01F));
    std::cout << "Nova Painter UV tests passed\n";
    return 0;
}

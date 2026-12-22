#pragma once
#include <cstddef>
#include <functional>
#include <vector>
namespace nova::uv {
struct Vec2 { float x{}; float y{}; };
struct Triangle { Vec2 a, b, c; };
struct Bounds { Vec2 min, max; };
struct Island { std::vector<std::size_t> triangle_indices; Bounds bounds{}; };
struct OverlapPair { std::size_t first{}, second{}; };
class UvMesh {
public:
 explicit UvMesh(std::vector<Triangle> triangles = {});
 const std::vector<Triangle>& triangles() const noexcept;
 const std::vector<Island>& islands() const noexcept;
 void rebuild_islands(float tolerance = 1.0e-5F);
 void translate_island(std::size_t island, Vec2 delta);
 void scale_island(std::size_t island, float factor);
 void rotate_island(std::size_t island, float radians);
 bool pack(float padding = 0.01F);
 std::vector<OverlapPair> find_aabb_overlaps() const;
private:
 std::vector<Triangle> triangles_; std::vector<Island> islands_;
 void recompute_bounds(Island& island);
 void apply_to_island(std::size_t island, const std::function<void(Vec2&)>& operation);
};
}

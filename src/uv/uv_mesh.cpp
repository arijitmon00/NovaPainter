#include "uv_mesh.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace nova::uv {
namespace {
struct Edge { Vec2 a, b; };

bool near(float a, float b, float epsilon) {
    return std::abs(a - b) <= epsilon;
}
bool same_point(Vec2 a, Vec2 b, float epsilon) {
    return near(a.x, b.x, epsilon) && near(a.y, b.y, epsilon);
}
bool same_edge(Edge a, Edge b, float epsilon) {
    return (same_point(a.a, b.a, epsilon) && same_point(a.b, b.b, epsilon)) ||
           (same_point(a.a, b.b, epsilon) && same_point(a.b, b.a, epsilon));
}
std::array<Edge, 3> edges(const Triangle& t) {
    return {{{t.a, t.b}, {t.b, t.c}, {t.c, t.a}}};
}
Vec2 center(const Bounds& b) {
    return {(b.min.x + b.max.x) * 0.5F, (b.min.y + b.max.y) * 0.5F};
}
bool finite(Vec2 p) { return std::isfinite(p.x) && std::isfinite(p.y); }
} // namespace

UvMesh::UvMesh(std::vector<Triangle> triangles) : triangles_(std::move(triangles)) {
    rebuild_islands();
}
const std::vector<Triangle>& UvMesh::triangles() const noexcept { return triangles_; }
const std::vector<Island>& UvMesh::islands() const noexcept { return islands_; }

void UvMesh::recompute_bounds(Island& island) {
    if (island.triangle_indices.empty()) {
        island.bounds = {};
        return;
    }
    const float inf = std::numeric_limits<float>::infinity();
    island.bounds = {{inf, inf}, {-inf, -inf}};
    for (const auto index : island.triangle_indices) {
        const auto& t = triangles_.at(index);
        for (const auto p : {t.a, t.b, t.c}) {
            island.bounds.min.x = std::min(island.bounds.min.x, p.x);
            island.bounds.min.y = std::min(island.bounds.min.y, p.y);
            island.bounds.max.x = std::max(island.bounds.max.x, p.x);
            island.bounds.max.y = std::max(island.bounds.max.y, p.y);
        }
    }
}

void UvMesh::rebuild_islands(float tolerance) {
    if (!(tolerance >= 0.0F) || !std::isfinite(tolerance))
        throw std::invalid_argument("UV tolerance must be finite and non-negative");

    islands_.clear();
    std::vector<std::size_t> parent(triangles_.size());
    std::iota(parent.begin(), parent.end(), 0);
    const auto root = [&parent](std::size_t i) {
        while (parent[i] != i) {
            parent[i] = parent[parent[i]];
            i = parent[i];
        }
        return i;
    };

    for (std::size_t i = 0; i < triangles_.size(); ++i) {
        const auto first = edges(triangles_[i]);
        for (std::size_t j = i + 1; j < triangles_.size(); ++j) {
            const auto second = edges(triangles_[j]);
            bool linked = false;
            for (const auto& a : first) {
                for (const auto& b : second) {
                    if (same_edge(a, b, tolerance)) { linked = true; break; }
                }
                if (linked) break;
            }
            if (linked) parent[root(j)] = root(i);
        }
    }

    std::vector<std::size_t> roots;
    for (std::size_t i = 0; i < triangles_.size(); ++i) {
        const auto representative = root(i);
        auto it = std::find(roots.begin(), roots.end(), representative);
        if (it == roots.end()) {
            roots.push_back(representative);
            islands_.push_back({});
            it = std::prev(roots.end());
        }
        islands_[static_cast<std::size_t>(std::distance(roots.begin(), it))]
            .triangle_indices.push_back(i);
    }
    for (auto& island : islands_) recompute_bounds(island);
}

void UvMesh::apply_to_island(
    std::size_t index, const std::function<void(Vec2&)>& operation) {
    if (index >= islands_.size()) throw std::out_of_range("UV island index");
    for (const auto ti : islands_[index].triangle_indices) {
        auto& t = triangles_[ti];
        operation(t.a); operation(t.b); operation(t.c);
    }
    recompute_bounds(islands_[index]);
}

void UvMesh::translate_island(std::size_t index, Vec2 delta) {
    if (!finite(delta)) throw std::invalid_argument("Translation must be finite");
    apply_to_island(index, [delta](Vec2& p) { p.x += delta.x; p.y += delta.y; });
}
void UvMesh::scale_island(std::size_t index, float factor) {
    if (!(factor > 0.0F) || !std::isfinite(factor))
        throw std::invalid_argument("Scale must be positive and finite");
    if (index >= islands_.size()) throw std::out_of_range("UV island index");
    const auto pivot = center(islands_[index].bounds);
    apply_to_island(index, [pivot, factor](Vec2& p) {
        p.x = pivot.x + (p.x - pivot.x) * factor;
        p.y = pivot.y + (p.y - pivot.y) * factor;
    });
}
void UvMesh::rotate_island(std::size_t index, float radians) {
    if (!std::isfinite(radians)) throw std::invalid_argument("Rotation must be finite");
    if (index >= islands_.size()) throw std::out_of_range("UV island index");
    const auto pivot = center(islands_[index].bounds);
    const float c = std::cos(radians), s = std::sin(radians);
    apply_to_island(index, [pivot, c, s](Vec2& p) {
        const float x = p.x - pivot.x, y = p.y - pivot.y;
        p.x = pivot.x + x * c - y * s;
        p.y = pivot.y + x * s + y * c;
    });
}

bool UvMesh::pack(float padding) {
    if (!(padding >= 0.0F) || padding >= 0.5F || !std::isfinite(padding))
        return false;

    struct Item { std::size_t index; float width; float height; };
    struct Placement { std::size_t index; Vec2 delta; };
    std::vector<Item> items;
    items.reserve(islands_.size());
    for (std::size_t i = 0; i < islands_.size(); ++i) {
        const auto& b = islands_[i].bounds;
        if (!finite(b.min) || !finite(b.max)) return false;
        items.push_back({i, b.max.x - b.min.x, b.max.y - b.min.y});
    }
    std::stable_sort(items.begin(), items.end(),
        [](const Item& a, const Item& b) { return a.height > b.height; });

    // Build a complete placement plan before changing the mesh. Failed packing
    // therefore leaves every UV coordinate untouched.
    std::vector<Placement> plan;
    plan.reserve(items.size());
    float x = padding, y = padding, row_height = 0.0F;
    for (const auto& item : items) {
        const float w = item.width + 2.0F * padding;
        const float h = item.height + 2.0F * padding;
        if (!std::isfinite(w) || !std::isfinite(h) || w > 1.0F || h > 1.0F)
            return false;
        if (x + w > 1.0F) { x = padding; y += row_height; row_height = 0.0F; }
        if (y + h > 1.0F) return false;
        const auto& b = islands_[item.index].bounds;
        plan.push_back({item.index, {x + padding - b.min.x, y + padding - b.min.y}});
        x += w;
        row_height = std::max(row_height, h);
    }
    for (const auto& p : plan) translate_island(p.index, p.delta);
    return true;
}

std::vector<OverlapPair> UvMesh::find_aabb_overlaps() const {
    std::vector<OverlapPair> result;
    for (std::size_t i = 0; i < islands_.size(); ++i) {
        for (std::size_t j = i + 1; j < islands_.size(); ++j) {
            const auto& a = islands_[i].bounds;
            const auto& b = islands_[j].bounds;
            if (a.min.x < b.max.x && a.max.x > b.min.x &&
                a.min.y < b.max.y && a.max.y > b.min.y)
                result.push_back({i, j});
        }
    }
    return result;
}
} // namespace nova::uv

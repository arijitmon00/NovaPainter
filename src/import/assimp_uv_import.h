#pragma once

#include "../uv/xatlas_unwrap.h"

#include <cstdint>
#include <string>
#include <vector>

struct aiMesh;

namespace nova::import {

struct AssimpUvMesh {
    std::vector<nova::uv::Vec3> positions;
    std::vector<std::uint32_t> indices;
    std::vector<std::uint32_t> source_vertex_indices;
    std::vector<float> uvs;
    std::uint32_t atlas_width{};
    std::uint32_t atlas_height{};
    std::uint32_t chart_count{};
};

struct AssimpUvImportResult {
    bool success{false};
    std::string error;
    AssimpUvMesh mesh;
};

// Converts one already-triangulated Assimp mesh and generates a fresh UV set.
// Material, node hierarchy, skinning, and animation data remain outside this adapter.
AssimpUvImportResult generate_uvs_for_assimp_mesh(
    const aiMesh& source,
    const nova::uv::UnwrapOptions& options = {});

} // namespace nova::import

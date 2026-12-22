#include "assimp_uv_import.h"

#include <assimp/mesh.h>

#include <limits>

namespace nova::import {

AssimpUvImportResult generate_uvs_for_assimp_mesh(
    const aiMesh& source, const nova::uv::UnwrapOptions& options) {
    AssimpUvImportResult result;
    if (source.mNumVertices == 0 || source.mVertices == nullptr) {
        result.error = "Assimp mesh has no vertex positions.";
        return result;
    }
    if (source.mNumFaces == 0 || source.mFaces == nullptr) {
        result.error = "Assimp mesh has no faces.";
        return result;
    }

    constexpr auto max_index_count = std::numeric_limits<std::uint32_t>::max();
    if (static_cast<std::uint64_t>(source.mNumFaces) * 3ULL > max_index_count) {
        result.error = "Assimp mesh has too many triangle indices for xatlas.";
        return result;
    }

    auto& output = result.mesh;
    output.positions.reserve(source.mNumVertices);
    for (unsigned int i = 0; i < source.mNumVertices; ++i) {
        const auto& p = source.mVertices[i];
        output.positions.push_back({p.x, p.y, p.z});
    }

    output.indices.reserve(static_cast<std::size_t>(source.mNumFaces) * 3U);
    for (unsigned int face_index = 0; face_index < source.mNumFaces; ++face_index) {
        const auto& face = source.mFaces[face_index];
        if (face.mNumIndices != 3 || face.mIndices == nullptr) {
            result.error = "Assimp mesh is not triangulated; import it with aiProcess_Triangulate.";
            return result;
        }
        for (unsigned int corner = 0; corner < 3; ++corner) {
            const unsigned int index = face.mIndices[corner];
            if (index >= source.mNumVertices) {
                result.error = "Assimp face contains an out-of-range vertex index.";
                return result;
            }
            output.indices.push_back(static_cast<std::uint32_t>(index));
        }
    }

    auto unwrapped = nova::uv::unwrap_with_xatlas(
        output.positions, output.indices, options);
    if (!unwrapped.success) {
        result.error = "UV generation failed: " + unwrapped.error;
        return result;
    }

    output.source_vertex_indices = std::move(unwrapped.mesh.source_vertex_indices);
    output.uvs = std::move(unwrapped.mesh.uvs);
    output.indices = std::move(unwrapped.mesh.indices);
    output.atlas_width = unwrapped.mesh.atlas_width;
    output.atlas_height = unwrapped.mesh.atlas_height;
    output.chart_count = unwrapped.mesh.chart_count;
    result.success = true;
    return result;
}

} // namespace nova::import

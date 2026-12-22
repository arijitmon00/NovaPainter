#include "xatlas_unwrap.h"
#include <xatlas.h>
#include <cmath>
#include <limits>
namespace nova::uv {
UnwrapResult unwrap_with_xatlas(const std::vector<Vec3>& positions,
    const std::vector<std::uint32_t>& triangle_indices, const UnwrapOptions& options) {
    UnwrapResult result;
    if (positions.empty()) { result.error = "Input position array is empty."; return result; }
    if (triangle_indices.empty() || triangle_indices.size() % 3 != 0) {
        result.error = "Index array must contain complete triangles."; return result;
    }
    if (options.resolution == 0 || options.padding >= options.resolution) {
        result.error = "Atlas resolution must be non-zero and larger than padding."; return result;
    }
    if (!(options.texels_per_unit >= 0.0F) || !std::isfinite(options.texels_per_unit)) {
        result.error = "Texels per unit must be finite and non-negative."; return result;
    }
    if (positions.size() > std::numeric_limits<std::uint32_t>::max() ||
        triangle_indices.size() > std::numeric_limits<std::uint32_t>::max()) {
        result.error = "Input mesh exceeds xatlas 32-bit index limits."; return result;
    }
    for (const auto index : triangle_indices) {
        if (index >= positions.size()) { result.error = "Triangle index is out of range."; return result; }
    }
    for (const auto& p : positions) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
            result.error = "Position data contains a non-finite coordinate."; return result;
        }
    }

    xatlas::Atlas* atlas = xatlas::Create();
    if (!atlas) { result.error = "xatlas could not create an atlas."; return result; }
    xatlas::MeshDecl declaration{};
    declaration.vertexPositionData = positions.data();
    declaration.vertexCount = static_cast<std::uint32_t>(positions.size());
    declaration.vertexPositionStride = sizeof(Vec3);
    declaration.indexData = triangle_indices.data();
    declaration.indexCount = static_cast<std::uint32_t>(triangle_indices.size());
    declaration.indexFormat = xatlas::IndexFormat::UInt32;

    const auto add_error = xatlas::AddMesh(atlas, declaration);
    if (add_error != xatlas::AddMeshError::Success) {
        result.error = std::string("xatlas AddMesh failed: ") + xatlas::StringForEnum(add_error);
        xatlas::Destroy(atlas);
        return result;
    }

    xatlas::ChartOptions chart_options{};
    xatlas::PackOptions pack_options{};
    pack_options.resolution = options.resolution;
    pack_options.padding = options.padding;
    pack_options.rotateCharts = options.rotate_charts;
    pack_options.texelsPerUnit = options.texels_per_unit;
    xatlas::Generate(atlas, chart_options, pack_options);

    if (atlas->meshCount != 1 || atlas->meshes == nullptr) {
        result.error = "xatlas did not produce exactly one output mesh.";
        xatlas::Destroy(atlas); return result;
    }
    const xatlas::Mesh& mesh = atlas->meshes[0];
    if (mesh.vertexCount == 0 || mesh.indexCount == 0 ||
        mesh.vertexArray == nullptr || mesh.indexArray == nullptr) {
        result.error = "xatlas produced an empty output mesh.";
        xatlas::Destroy(atlas); return result;
    }

    result.mesh.source_vertex_indices.reserve(mesh.vertexCount);
    result.mesh.uvs.reserve(static_cast<std::size_t>(mesh.vertexCount) * 2);
    for (std::uint32_t i = 0; i < mesh.vertexCount; ++i) {
        const auto& vertex = mesh.vertexArray[i];
        result.mesh.source_vertex_indices.push_back(vertex.xref);
        result.mesh.uvs.push_back(vertex.uv[0] / static_cast<float>(atlas->width));
        result.mesh.uvs.push_back(vertex.uv[1] / static_cast<float>(atlas->height));
    }
    result.mesh.indices.assign(mesh.indexArray, mesh.indexArray + mesh.indexCount);
    result.mesh.atlas_width = atlas->width;
    result.mesh.atlas_height = atlas->height;
    result.mesh.chart_count = mesh.chartCount;
    result.success = true;
    xatlas::Destroy(atlas);
    return result;
}
} // namespace nova::uv

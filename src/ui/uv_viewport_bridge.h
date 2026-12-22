#pragma once

#include "uv_editor_widget.h"
#include "../import/assimp_uv_import.h"

namespace nova::ui {

// Converts the xatlas output into the lightweight data consumed by the UV
// editor. A renderer can consume the same generated vertex/index stream.
inline UvEditorMesh make_uv_editor_mesh(const nova::import::AssimpUvMesh& source) {
    UvEditorMesh result;
    result.indices.reserve(static_cast<qsizetype>(source.indices.size()));
    result.uvs.reserve(static_cast<qsizetype>(source.uvs.size() / 2U));
    for (std::size_t i = 0; i + 1 < source.uvs.size(); i += 2) {
        result.uvs.push_back(QPointF(source.uvs[i], source.uvs[i + 1]));
    }
    for (const auto index : source.indices) result.indices.push_back(index);
    return result;
}

} // namespace nova::ui

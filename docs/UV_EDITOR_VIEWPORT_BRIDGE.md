# UV editor and viewport bridge

This optional Qt 6 Widgets module displays generated xatlas UVs in a dedicated
UV canvas. It draws the 0–1 tile, a grid, and triangle outlines/fills. Mouse
wheel zooms; middle or right mouse drag pans; Fit resets the view.

## Build

Configure with the Assimp/xatlas options and Qt 6 Widgets available:

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_WITH_ASSIMP=ON -DNOVA_WITH_QT_UV_EDITOR=ON
    cmake --build build --config Release

## Handoff

After calling generate_uvs_for_assimp_mesh and checking result.success:

    auto editorMesh = nova::ui::make_uv_editor_mesh(result.mesh);
    uvEditorWidget->setMesh(std::move(editorMesh));

The returned AssimpUvMesh also contains positions and source_vertex_indices.
The future Vulkan viewport must build a render vertex stream by copying every
per-vertex attribute through source_vertex_indices and upload result.mesh.indices.
The Qt UV canvas and the renderer therefore use the same generated topology.

## Current boundaries

This is an initial UV display and navigation widget, not a full UV editor:
island selection, transforms, packing controls, UDIM tiles, texture display,
undo/redo, and editing are not implemented. It is not yet attached to a
QMainWindow or a Vulkan viewport because the repository does not currently
contain an application shell or renderer. The widget has not been compiled
against a local Qt 6 installation yet.

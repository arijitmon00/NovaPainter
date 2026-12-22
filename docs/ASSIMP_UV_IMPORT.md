# Assimp import → automatic UV generation

This optional adapter converts one Assimp aiMesh into xatlas input and returns
a generated UV vertex stream.

## Enable

Install Assimp with a CMake config package (for example, through vcpkg), then
configure from a Visual Studio Developer PowerShell:

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_WITH_ASSIMP=ON -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

xatlas is fetched by CMake. Assimp is found from the local package installation.
The default build keeps both dependencies disabled.

## C++ usage

Load the model with Assimp and request triangulation:

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        modelPath,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices);

    if (!scene || scene->mNumMeshes == 0) {
        // Report importer.GetErrorString() to the UI/log.
        return;
    }

    const aiMesh& source = *scene->mMeshes[0];
    auto result = nova::import::generate_uvs_for_assimp_mesh(source);

    if (!result.success) {
        // Report result.error to the UI/log.
        return;
    }

The returned positions and indices describe the generated UV mesh. The UV
array stores (u, v) pairs, and source_vertex_indices maps each generated UV
vertex back to its original Assimp vertex. For every generated vertex i,
copy per-vertex attributes from source_vertex_indices[i] (including normals,
tangents, colors, and skin weights) before building the render mesh.

## Adapter contract

- Requires a mesh with positions and triangle faces.
- Rejects non-triangle faces; request aiProcess_Triangulate from Assimp.
- xatlas may duplicate vertices at chart seams, so the returned index buffer
  references the generated vertex stream, not the original Assimp stream.
- The adapter does not modify the source aiMesh.

## Scope and verification

- Supports one aiMesh per call; complete scene traversal is not yet included.
- Materials, node transforms, skinning, and animation are not transferred.
- Generated UVs are not yet connected to the Qt UV editor, Vulkan renderer,
  project serialization, or undo/redo.
- The optional Assimp + xatlas configuration has not yet been compiled or
  runtime-tested. Run the commands above on a machine with the dependencies
  installed before treating this integration as verified.

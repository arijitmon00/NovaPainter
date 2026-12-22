#include "model_loader.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <limits>

namespace nova::import {

ModelLoadResult load_model_file(const std::string& path)
{
    ModelLoadResult result;
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals |
        aiProcess_ImproveCacheLocality |
        aiProcess_SortByPType |
        aiProcess_ValidateDataStructure);

    if (!scene || !scene->HasMeshes()) {
        result.error = importer.GetErrorString();
        if (result.error.empty())
            result.error = "The file contains no readable mesh geometry.";
        return result;
    }

    result.model.source_path = path;
    result.model.mesh_count = scene->mNumMeshes;

    for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        const aiMesh* mesh = scene->mMeshes[meshIndex];
        if (!mesh || !mesh->HasPositions())
            continue;

        const std::uint64_t base = result.model.vertices.size();
        if (base + mesh->mNumVertices >
            static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max())) {
            result.error = "Model is too large for 32-bit index buffers.";
            result.model = {};
            return result;
        }

        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            ModelVertex vertex{};
            const aiVector3D& p = mesh->mVertices[i];
            vertex.position[0] = p.x;
            vertex.position[1] = p.y;
            vertex.position[2] = p.z;

            if (mesh->HasNormals()) {
                const aiVector3D& n = mesh->mNormals[i];
                vertex.normal[0] = n.x;
                vertex.normal[1] = n.y;
                vertex.normal[2] = n.z;
            }
            if (mesh->HasTextureCoords(0)) {
                const aiVector3D& uv = mesh->mTextureCoords[0][i];
                vertex.uv[0] = uv.x;
                vertex.uv[1] = uv.y;
            }
            result.model.vertices.push_back(vertex);
        }

        for (unsigned int faceIndex = 0; faceIndex < mesh->mNumFaces; ++faceIndex) {
            const aiFace& face = mesh->mFaces[faceIndex];
            if (face.mNumIndices != 3)
                continue;
            for (unsigned int corner = 0; corner < 3; ++corner)
                result.model.indices.push_back(
                    static_cast<std::uint32_t>(base + face.mIndices[corner]));
        }
    }

    if (result.model.vertices.empty() || result.model.indices.empty()) {
        result.error = "No triangle geometry was found in the selected file.";
        result.model = {};
        return result;
    }

    result.success = true;
    return result;
}

} // namespace nova::import

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nova::import {

struct ModelVertex {
    float position[3]{};
    float normal[3]{};
    float uv[2]{};
};

struct ModelData {
    std::vector<ModelVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::uint32_t mesh_count{};
    std::string source_path;
};

struct ModelLoadResult {
    bool success{false};
    std::string error;
    ModelData model;
};

// Loads triangulated mesh geometry from formats supported by Assimp (including
// OBJ and FBX). This CPU-side data is ready for a later Vulkan buffer upload.
ModelLoadResult load_model_file(const std::string& path);

} // namespace nova::import

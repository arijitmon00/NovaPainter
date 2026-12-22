#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace nova::material {

enum class Channel { BaseColor, Roughness, Metallic, Normal, Height, Opacity, Emissive, AmbientOcclusion };
enum class BlendMode { Normal, Multiply, Add, Screen };

struct Image {
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::uint8_t components{0};
    std::vector<float> pixels;

    bool valid() const noexcept;
    std::size_t pixel_count() const noexcept;
    float component(std::size_t pixel, std::uint8_t channel) const;
};

struct Layer {
    std::string name;
    bool visible{true};
    float opacity{1.0F};
    BlendMode blend_mode{BlendMode::Normal};
    std::map<Channel, Image> channels;
    std::optional<Image> mask;
};

struct CompositeResult {
    bool success{false};
    Image image;
    std::string error;
};

class MaterialStack {
public:
    void set_base(Channel channel, Image image);
    bool add_layer(Layer layer, std::string* error = nullptr);
    bool replace_layer(std::size_t index, Layer layer, std::string* error = nullptr);
    bool remove_layer(std::size_t index);
    bool move_layer(std::size_t from, std::size_t to);
    const std::vector<Layer>& layers() const noexcept;
    const std::map<Channel, Image>& base_channels() const noexcept;
    CompositeResult composite(Channel channel) const;

private:
    std::map<Channel, Image> base_;
    std::vector<Layer> layers_;
    bool validate_layer(const Layer& layer, std::string& error) const;
};

} // namespace nova::material

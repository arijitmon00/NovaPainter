#include "material_stack.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace nova::material {
namespace {
float clamp01(float value) { return std::clamp(value, 0.0F, 1.0F); }

float blend(float base, float top, BlendMode mode) {
    switch (mode) {
    case BlendMode::Normal: return top;
    case BlendMode::Multiply: return base * top;
    case BlendMode::Add: return clamp01(base + top);
    case BlendMode::Screen: return 1.0F - (1.0F - base) * (1.0F - top);
    }
    return top;
}
}

bool Image::valid() const noexcept {
    if (width == 0 || height == 0 || components == 0 || components > 4) return false;
    const auto count = static_cast<std::uint64_t>(width) * height * components;
    return count == pixels.size() &&
        std::all_of(pixels.begin(), pixels.end(), [](float v) { return std::isfinite(v); });
}

std::size_t Image::pixel_count() const noexcept {
    return static_cast<std::size_t>(width) * height;
}

float Image::component(std::size_t pixel, std::uint8_t channel) const {
    if (!valid() || pixel >= pixel_count() || channel >= components)
        return 0.0F;
    return pixels[pixel * components + channel];
}

void MaterialStack::set_base(Channel channel, Image image) {
    base_[channel] = std::move(image);
}

bool MaterialStack::validate_layer(const Layer& layer, std::string& error) const {
    if (layer.name.empty()) { error = "Layer name must not be empty."; return false; }
    if (!std::isfinite(layer.opacity) || layer.opacity < 0.0F || layer.opacity > 1.0F) {
        error = "Layer opacity must be between 0 and 1."; return false;
    }
    const Image* reference = nullptr;
    for (const auto& [channel, image] : layer.channels) {
        (void)channel;
        if (!image.valid()) { error = "Layer contains an invalid channel image."; return false; }
        if (!reference) reference = &image;
        else if (image.width != reference->width || image.height != reference->height) {
            error = "All channel images in a layer must have identical dimensions."; return false;
        }
    }
    if (layer.mask) {
        if (!layer.mask->valid() || layer.mask->components != 1) {
            error = "Layer mask must be a valid single-channel image."; return false;
        }
        if (reference && (layer.mask->width != reference->width || layer.mask->height != reference->height)) {
            error = "Layer mask dimensions must match the layer channel images."; return false;
        }
    }
    return true;
}

bool MaterialStack::add_layer(Layer layer, std::string* error) {
    std::string reason;
    if (!validate_layer(layer, reason)) { if (error) *error = reason; return false; }
    layers_.push_back(std::move(layer));
    return true;
}

bool MaterialStack::replace_layer(std::size_t index, Layer layer, std::string* error) {
    if (index >= layers_.size()) { if (error) *error = "Layer index is out of range."; return false; }
    std::string reason;
    if (!validate_layer(layer, reason)) { if (error) *error = reason; return false; }
    layers_[index] = std::move(layer);
    return true;
}

bool MaterialStack::remove_layer(std::size_t index) {
    if (index >= layers_.size()) return false;
    layers_.erase(layers_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool MaterialStack::move_layer(std::size_t from, std::size_t to) {
    if (from >= layers_.size() || to >= layers_.size()) return false;
    if (from == to) return true;
    Layer moving = std::move(layers_[from]);
    layers_.erase(layers_.begin() + static_cast<std::ptrdiff_t>(from));
    layers_.insert(layers_.begin() + static_cast<std::ptrdiff_t>(to), std::move(moving));
    return true;
}

const std::vector<Layer>& MaterialStack::layers() const noexcept { return layers_; }
const std::map<Channel, Image>& MaterialStack::base_channels() const noexcept { return base_; }

CompositeResult MaterialStack::composite(Channel channel) const {
    CompositeResult result;
    const Image* reference = nullptr;
    const auto base = base_.find(channel);
    if (base != base_.end()) {
        if (!base->second.valid()) { result.error = "Base channel image is invalid."; return result; }
        result.image = base->second;
        reference = &base->second;
    }
    for (const auto& layer : layers_) {
        if (!layer.visible) continue;
        const auto it = layer.channels.find(channel);
        if (it == layer.channels.end()) continue;
        const Image& top = it->second;
        if (!top.valid()) { result.error = "Layer channel image is invalid."; return result; }
        if (reference && (top.width != reference->width || top.height != reference->height ||
                          top.components != reference->components)) {
            result.error = "Composited images must have matching dimensions and component counts.";
            return result;
        }
        if (!reference) {
            result.image = Image{top.width, top.height, top.components,
                                 std::vector<float>(top.pixels.size(), 0.0F)};
            reference = &result.image;
        }
        for (std::size_t pixel = 0; pixel < top.pixel_count(); ++pixel) {
            const float mask = layer.mask ? clamp01(layer.mask->pixels[pixel]) : 1.0F;
            const float alpha = clamp01(layer.opacity * mask);
            for (std::uint8_t component = 0; component < top.components; ++component) {
                const auto offset = pixel * top.components + component;
                const float source = clamp01(top.pixels[offset]);
                const float destination = clamp01(result.image.pixels[offset]);
                const float mixed = blend(destination, source, layer.blend_mode);
                result.image.pixels[offset] = destination * (1.0F - alpha) + mixed * alpha;
            }
        }
    }
    if (!reference) { result.error = "No image exists for the requested material channel."; return result; }
    result.success = true;
    return result;
}

} // namespace nova::material

#include "../src/material/material_stack.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAILED: " << message << '\n'; std::exit(EXIT_FAILURE); }
}
nova::material::Image rgba(float r, float g, float b, float a = 1.0F) {
    return {1, 1, 4, {r, g, b, a}};
}
}

int main() {
    using namespace nova::material;
    MaterialStack stack;
    stack.set_base(Channel::BaseColor, rgba(0.2F, 0.2F, 0.2F));
    Layer paint;
    paint.name = "Red paint";
    paint.channels[Channel::BaseColor] = rgba(1.0F, 0.0F, 0.0F);
    paint.opacity = 0.5F;
    expect(stack.add_layer(paint), "valid paint layer should be accepted");

    const auto painted = stack.composite(Channel::BaseColor);
    expect(painted.success, "base color should composite");
    expect(std::abs(painted.image.pixels[0] - 0.6F) < 1.0e-5F, "red should blend at 50 percent");
    expect(std::abs(painted.image.pixels[1] - 0.1F) < 1.0e-5F, "green should blend at 50 percent");

    Layer multiply;
    multiply.name = "Darken";
    multiply.blend_mode = BlendMode::Multiply;
    multiply.channels[Channel::BaseColor] = rgba(0.5F, 0.5F, 0.5F);
    expect(stack.add_layer(multiply), "multiply layer should be accepted");
    const auto darkened = stack.composite(Channel::BaseColor);
    expect(darkened.success && std::abs(darkened.image.pixels[0] - 0.3F) < 1.0e-5F,
           "multiply should darken composited result");

    Layer hidden;
    hidden.name = "Hidden layer";
    hidden.visible = false;
    hidden.channels[Channel::BaseColor] = rgba(0.0F, 0.0F, 0.0F);
    expect(stack.add_layer(hidden), "hidden layer should be accepted");
    const auto hiddenResult = stack.composite(Channel::BaseColor);
    expect(std::abs(hiddenResult.image.pixels[0] - darkened.image.pixels[0]) < 1.0e-5F,
           "hidden layer should not affect composite");

    Layer invalid;
    invalid.name = "Bad opacity";
    invalid.opacity = 1.5F;
    invalid.channels[Channel::Roughness] = {1, 1, 1, {0.5F}};
    std::string error;
    expect(!stack.add_layer(invalid, &error) && !error.empty(), "invalid opacity should be rejected");
    expect(!stack.move_layer(0, 99), "out-of-range layer move should fail");
    expect(stack.move_layer(0, 1), "valid layer reorder should work");
    expect(stack.remove_layer(2), "layer removal should work");
    expect(!stack.composite(Channel::Metallic).success, "missing channel should report failure");

    std::cout << "material stack tests passed\n";
    return EXIT_SUCCESS;
}

#include "../src/painting/paint_texture_upload.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    nova::painting::PaintCanvas canvas;
    canvas.width = 2;
    canvas.height = 1;
    canvas.rgba = {0.0F, 0.5F, 1.0F, 1.0F, 1.2F, -0.2F, 0.25F, 0.0F};

    nova::painting::PaintTextureUpload upload;
    std::string error;
    expect(nova::painting::make_texture_upload(canvas, upload, &error),
           "valid canvas converts");
    expect(upload.valid(), "upload snapshot is valid");
    expect(upload.width == 2 && upload.height == 1, "dimensions preserved");
    expect(upload.rgba8.size() == 8, "RGBA byte count");
    expect(upload.rgba8[0] == 0 && upload.rgba8[1] == 128 &&
           upload.rgba8[2] == 255 && upload.rgba8[3] == 255,
           "float channels convert with rounding");
    expect(upload.rgba8[4] == 255 && upload.rgba8[5] == 0 &&
           upload.rgba8[6] == 64 && upload.rgba8[7] == 0,
           "channels clamp to normalized range");

    nova::painting::PaintCanvas invalid;
    expect(!nova::painting::make_texture_upload(invalid, upload, &error),
           "invalid canvas rejected");
    expect(error == "Paint canvas is invalid.", "invalid canvas error is reported");
    expect(upload.width == 2 && upload.height == 1,
           "failed conversion leaves previous output unchanged");

    canvas.rgba[0] = std::numeric_limits<float>::quiet_NaN();
    expect(!nova::painting::make_texture_upload(canvas, upload, &error),
           "non-finite channel rejected");
    expect(error == "Paint canvas contains a non-finite channel.",
           "non-finite channel error is reported");

    std::cout << "Paint texture upload conversion tests passed.\n";
    return EXIT_SUCCESS;
}

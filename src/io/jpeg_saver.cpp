#include "raytracer/io/jpeg_saver.hpp"

// The header holds the code of the library: this is the only file of the project that asks for
// it with this define (see ADR 11).
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <cmath>
#include <stdexcept>
#include <vector>

namespace raytracer {

namespace {

// From 1 (small file, visible blocks) to 100 (big file). Above 90 the library keeps the full
// resolution of the colours, which keeps the edges of the shapes sharp (see ADR 11).
constexpr int kQuality = 95;

// Turns a colour component from the range 0 to 1 into a byte from 0 to 255.
// Below 0 gives 0 and above 1 gives 255. "!(value > 0.0)" also catches NaN ("not a number"),
// which would otherwise not be a valid number to round.
// PngSaver has the same function: each saver keeps its own copy, so that adding a format never
// changes the existing ones.
unsigned char toByte(double value) {
  if (!(value > 0.0)) {
    return 0;
  }
  if (value >= 1.0) {
    return 255;
  }
  return static_cast<unsigned char>(std::lround(value * 255.0));
}

}  // namespace

void JpegSaver::save(const Image& image, const std::string& path) {
  // The library has nothing to encode in an image with no pixels, so we refuse it here, with a
  // message of our own.
  if (image.width() == 0 || image.height() == 0) {
    throw std::runtime_error("JpegSaver: cannot save an image with no pixels to \"" + path + "\"");
  }

  // The library wants the pixels as bytes: red, green and blue of each pixel, row by row from the
  // top left. That is the order our Image uses too, so we read the pixels the same way.
  std::vector<unsigned char> bytes;
  bytes.reserve(static_cast<std::size_t>(image.width()) * image.height() * 3);
  for (unsigned int y = 0; y < image.height(); ++y) {
    for (unsigned int x = 0; x < image.width(); ++x) {
      const Colour& colour = image.pixel(x, y);
      bytes.push_back(toByte(colour.r()));
      bytes.push_back(toByte(colour.g()));
      bytes.push_back(toByte(colour.b()));
    }
  }

  // The library returns 0 when it fails and something else when it works. It does not say why,
  // so the message only says that the file could not be written. The 3 is the number of
  // components of each pixel: red, green and blue.
  int width = static_cast<int>(image.width());
  int height = static_cast<int>(image.height());
  if (stbi_write_jpg(path.c_str(), width, height, 3, bytes.data(), kQuality) == 0) {
    throw std::runtime_error("JpegSaver: cannot save \"" + path + "\"");
  }
}

}  // namespace raytracer

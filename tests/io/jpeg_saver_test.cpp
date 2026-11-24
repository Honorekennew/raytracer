// The implementation of the library that reads JPEG files lives in this file (the one that writes
// them lives in jpeg_saver.cpp). See ADR 11.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "raytracer/colour/colour.hpp"
#include "raytracer/io/image_saver.hpp"
#include "raytracer/io/jpeg_saver.hpp"
#include "raytracer/render/image.hpp"

using raytracer::Colour;
using raytracer::Image;
using raytracer::ImageSaver;
using raytracer::JpegSaver;

namespace {

// JPEG loses information, so a colour read back is close to the saved one, not equal to it.
// With a quality of 95 and flat areas, the error is a few units out of 255, and 12 leaves room.
constexpr int kTolerance = 12;

// A path in the folder where the tests run (the build folder). The file is deleted when the test
// ends, even if it fails. Same idea as in png_saver_test.cpp.
class TempFile {
 public:
  explicit TempFile(const std::string& name) : _path(name) {}
  ~TempFile() {
    std::error_code ignored;
    std::filesystem::remove(_path, ignored);
  }

  // The object owns the file: a copy would delete it a second time.
  TempFile(const TempFile&) = delete;
  TempFile& operator=(const TempFile&) = delete;
  std::string path() const { return _path.string(); }

 private:
  std::filesystem::path _path;
};

// A JPEG read back as 8-bit red, green and blue: 3 bytes for each pixel, row by row from the top.
struct Decoded {
  int width = 0;
  int height = 0;
  std::vector<unsigned char> bytes;

  // The component "channel" (0 red, 1 green, 2 blue) of the pixel (x, y).
  int at(int x, int y, int channel) const {
    return bytes[3 * (static_cast<std::size_t>(y) * width + x) + channel];
  }
};

Decoded readJpeg(const std::string& path) {
  int width = 0;
  int height = 0;
  int channelsInFile = 0;
  // The last argument, 3, asks for red, green and blue whatever the file holds.
  std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
      stbi_load(path.c_str(), &width, &height, &channelsInFile, 3), &stbi_image_free);
  REQUIRE(pixels != nullptr);

  Decoded decoded;
  decoded.width = width;
  decoded.height = height;
  decoded.bytes.assign(pixels.get(), pixels.get() + static_cast<std::size_t>(width) * height * 3);
  return decoded;
}

// True if the pixel (x, y) is within the tolerance of (red, green, blue), each from 0 to 255.
bool isClose(const Decoded& decoded, int x, int y, int red, int green, int blue) {
  return std::abs(decoded.at(x, y, 0) - red) <= kTolerance &&
         std::abs(decoded.at(x, y, 1) - green) <= kTolerance &&
         std::abs(decoded.at(x, y, 2) - blue) <= kTolerance;
}

// An image of "size" by "size" pixels, all of the same colour.
Image flatImage(unsigned int size, const Colour& colour) {
  Image image(size, size);
  for (unsigned int y = 0; y < size; ++y) {
    for (unsigned int x = 0; x < size; ++x) {
      image.setPixel(x, y, colour);
    }
  }
  return image;
}

}  // namespace

// 0.2 * 255 = 51, 0.4 * 255 = 102, 0.6 * 255 = 153.
TEST_CASE("JpegSaver writes a JPEG with the size and the colour of the image", "[jpeg_saver]") {
  Image image = flatImage(16, Colour(0.2, 0.4, 0.6));
  TempFile file("raytracer_jpeg_saver_colour.jpg");
  JpegSaver jpegSaver;
  ImageSaver& saver = jpegSaver;

  saver.save(image, file.path());

  Decoded decoded = readJpeg(file.path());
  REQUIRE(decoded.width == 16);
  REQUIRE(decoded.height == 16);
  REQUIRE(isClose(decoded, 0, 0, 51, 102, 153));
  REQUIRE(isClose(decoded, 15, 15, 51, 102, 153));
}

TEST_CASE("JpegSaver keeps the image the right way up and the right way round", "[jpeg_saver]") {
  // 16 by 16 pixels. Only the top left quarter (x and y from 0 to 7) is red: the edges of the
  // quarter are on the borders of the 8 by 8 blocks of JPEG, so they stay sharp.
  Image image(16, 16);
  for (unsigned int y = 0; y < 8; ++y) {
    for (unsigned int x = 0; x < 8; ++x) {
      image.setPixel(x, y, Colour(1, 0, 0));
    }
  }
  TempFile file("raytracer_jpeg_saver_orientation.jpg");
  JpegSaver saver;

  saver.save(image, file.path());

  Decoded decoded = readJpeg(file.path());
  REQUIRE(isClose(decoded, 3, 3, 255, 0, 0));    // top left: red
  REQUIRE(isClose(decoded, 12, 3, 0, 0, 0));     // top right: black
  REQUIRE(isClose(decoded, 3, 12, 0, 0, 0));     // bottom left: black
  REQUIRE(isClose(decoded, 12, 12, 0, 0, 0));    // bottom right: black
}

TEST_CASE("JpegSaver saves a colour component below 0 as 0 and above 1 as 255", "[jpeg_saver]") {
  Image image = flatImage(8, Colour(2, -1, 0));
  TempFile file("raytracer_jpeg_saver_clamp.jpg");
  JpegSaver saver;

  saver.save(image, file.path());

  Decoded decoded = readJpeg(file.path());
  REQUIRE(isClose(decoded, 4, 4, 255, 0, 0));
}

TEST_CASE("JpegSaver overwrites an existing file", "[jpeg_saver]") {
  TempFile file("raytracer_jpeg_saver_overwrite.jpg");
  JpegSaver saver;
  saver.save(flatImage(8, Colour(1, 1, 1)), file.path());

  saver.save(flatImage(16, Colour(1, 1, 1)), file.path());

  Decoded decoded = readJpeg(file.path());
  REQUIRE(decoded.width == 16);
  REQUIRE(decoded.height == 16);
}

TEST_CASE("JpegSaver throws when the file can't be written", "[jpeg_saver]") {
  Image image(1, 1);
  std::filesystem::path path = std::filesystem::path("raytracer_no_such_folder") / "image.jpg";
  JpegSaver saver;

  REQUIRE_THROWS_AS(saver.save(image, path.string()), std::runtime_error);
}

TEST_CASE("JpegSaver throws when the image has no pixels", "[jpeg_saver]") {
  Image image(0, 0);
  TempFile file("raytracer_jpeg_saver_empty.jpg");
  JpegSaver saver;

  REQUIRE_THROWS_AS(saver.save(image, file.path()), std::runtime_error);
}

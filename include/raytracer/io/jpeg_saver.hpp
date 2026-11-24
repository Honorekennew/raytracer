#pragma once

#include <string>

#include "raytracer/io/image_saver.hpp"
#include "raytracer/render/image.hpp"

namespace raytracer {

// An ImageSaver that encodes the image as a JPEG (with the stb_image_write library, see ADR 11)
// and writes it to disk.
class JpegSaver : public ImageSaver {
 public:
  // Saves the image as a JPEG file at "path", with 8 bits for each of red, green and blue.
  //
  // Each colour component goes from 0 to 1 in the image, and from 0 to 255 before the
  // compression: 0 becomes 0, 1 becomes 255, and the values in between are rounded to the nearest
  // whole number. A component below 0 is saved as 0 and a component above 1 as 255.
  //
  // JPEG is lossy: the colours read back from the file are close to the ones of the image, not
  // equal to them. Use PngSaver when the exact values matter.
  //
  // An existing file at "path" is overwritten. Throws std::runtime_error if the file can't be
  // written (for example, the folder doesn't exist) or if the image has no pixels.
  void save(const Image& image, const std::string& path) override;
};

}  // namespace raytracer

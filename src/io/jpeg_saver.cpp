#include "raytracer/io/jpeg_saver.hpp"

#include <stdexcept>

namespace raytracer {

// Stub for the red step of the tests: nothing is written yet.
void JpegSaver::save(const Image&, const std::string& path) {
  throw std::runtime_error("JpegSaver: not implemented, cannot save \"" + path + "\"");
}

}  // namespace raytracer

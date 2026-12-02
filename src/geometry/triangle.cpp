#include "raytracer/geometry/triangle.hpp"

#include <stdexcept>
#include <utility>

namespace raytracer {

Triangle::Triangle(const Vector& a, const Vector& b, const Vector& c,
                   std::shared_ptr<const Material> material)
    : _a(a), _ab(b - a), _ac(c - a), _material(std::move(material)) {
  if (_material == nullptr) {
    throw std::invalid_argument("Triangle: the material must not be null");
  }
}

const Material& Triangle::material() const { return *_material; }

// Moller-Trumbore. A point of the ray is O + t * D, and a point of the triangle is
// A + u * AB + v * AC. Where they are equal, three numbers t, u and v solve three equations, which
// the cross and dot products solve in a few lines:
//   p = D x AC,   det = AB . p,   s = O - A,   q = s x AB
//   u = (s . p) / det,   v = (D . q) / det,   t = (AC . q) / det
std::optional<Hit> Triangle::hit(const Ray& ray) const {
  Vector p = ray.direction().cross(_ac);
  double det = _ab.dot(p);

  // det is 0 when the ray runs along the plane of the triangle (or when the triangle has no area):
  // the ray never reaches it, and we can't divide by 0.
  if (det == 0.0) {
    return std::nullopt;
  }

  Vector s = ray.origin() - _a;
  double u = s.dot(p) / det;
  if (u < 0.0 || u > 1.0) {
    return std::nullopt;
  }

  Vector q = s.cross(_ab);
  double v = ray.direction().dot(q) / det;
  if (v < 0.0 || u + v > 1.0) {
    return std::nullopt;
  }

  // The triangle must be in front of the origin: t > 0, as every shape promises.
  double t = _ac.dot(q) / det;
  if (t <= 0.0) {
    return std::nullopt;
  }

  // det is not 0 here, so AB and AC are not parallel and their cross product is not (0, 0, 0): it
  // can be made 1 long.
  Vector normal = _ab.cross(_ac).normalised();
  return Hit(t, ray.at(t), normal, *_material);
}

}  // namespace raytracer

#pragma once

#include <memory>
#include <optional>

#include "raytracer/geometry/hit.hpp"
#include "raytracer/geometry/ray.hpp"
#include "raytracer/geometry/shape.hpp"
#include "raytracer/material/material.hpp"
#include "raytracer/math/vector.hpp"

namespace raytracer {

// A triangle: three corners A, B and C, and a material that decides the colour of the pixels that
// show it. A mesh, the way our partner studios build their sets, is a list of triangles.
//
// A triangle lies in a plane, so a ray meets it in two steps: it meets the plane, then the point
// must be inside the triangle. A point of the triangle is A + u * (B - A) + v * (C - A) with
// u >= 0, v >= 0 and u + v <= 1 (the edges belong to the triangle). The Moller-Trumbore algorithm
// finds t, u and v together with dot and cross products, and no division except by one number.
//
// The normal of a hit is (B - A) x (C - A), made 1 long. It depends on the order of the corners,
// and it is the same from both sides of the triangle: it does not turn towards the ray, like the
// normal of a Plane. Give the corners in the order that points the normal towards the camera.
class Triangle : public Shape {
 public:
  // Creates a triangle with the corners "a", "b" and "c", and the given "material".
  // Throws std::invalid_argument if "material" is null: the triangle could not be shaded.
  //
  // Three corners on one line make a triangle with no area and no normal. It is accepted, and no
  // ray hits it.
  Triangle(const Vector& a, const Vector& b, const Vector& c,
           std::shared_ptr<const Material> material);

  // Read-only access to the material.
  const Material& material() const;

  // Returns where the ray hits the triangle (the point and the normal), or nothing if the ray is
  // parallel to the triangle, if it passes outside it, or if the triangle is behind the ray. See
  // Shape for what a hit promises.
  std::optional<Hit> hit(const Ray& ray) const override;

 private:
  Vector _a;
  // The two sides that leave the corner A: B - A and C - A. They are all the algorithm needs.
  Vector _ab;
  Vector _ac;
  std::shared_ptr<const Material> _material;
};

}  // namespace raytracer

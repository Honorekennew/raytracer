#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "raytracer/geometry/ray.hpp"
#include "raytracer/math/vector.hpp"
#include "test_helpers.hpp"

using Catch::Matchers::WithinAbs;
using raytracer::Ray;
using raytracer::Vector;

TEST_CASE("Vector add", "[vector]") {
  Vector a(1, 2, 3);
  Vector b(4, 5, 6);

  requireVectorsEqual(a + b, Vector(5, 7, 9));
}

TEST_CASE("Vector subtract", "[vector]") {
  Vector a(-1, 4, 0);
  Vector b(-5, 2, 1);

  requireVectorsEqual(a - b, Vector(4, 2, -1));
}

TEST_CASE("Vector scalar multiply (scalar * vector)", "[vector]") {
  Vector v(1, -2, 3);

  requireVectorsEqual(2.0 * v, Vector(2, -4, 6));
}

TEST_CASE("Vector scalar multiply (vector * scalar)", "[vector]") {
  Vector v(1, -2, 3);

  requireVectorsEqual(v * 2.0, Vector(2, -4, 6));
}

// 1 * 4 + 2 * -5 + 3 * 6 = 4 - 10 + 18 = 12
TEST_CASE("Vector dot product", "[vector]") {
  Vector a(1, 2, 3);
  Vector b(4, -5, 6);

  REQUIRE_THAT(a.dot(b), WithinAbs(12.0, tolerance));
}

// The cross product of (1, 2, 3) and (4, 5, 6), component by component:
//   x = 2 * 6 - 3 * 5 = -3     y = 3 * 4 - 1 * 6 = 6     z = 1 * 5 - 2 * 4 = -3
TEST_CASE("Vector cross", "[vector]") {
  Vector a(1, 2, 3);
  Vector b(4, 5, 6);

  requireVectorsEqual(a.cross(b), Vector(-3, 6, -3));
}

// The order of the operands counts: x cross y is +z (the third axis, z forward), and y cross x is
// the opposite, -z. A vector crossed with itself, or with a vector that points the same way, has no
// area between them: (0, 0, 0).
TEST_CASE("Vector cross depends on the order and is zero for parallel vectors", "[vector]") {
  Vector x(1, 0, 0);
  Vector y(0, 1, 0);

  requireVectorsEqual(x.cross(y), Vector(0, 0, 1));
  requireVectorsEqual(y.cross(x), Vector(0, 0, -1));
  requireVectorsEqual(x.cross(x), Vector(0, 0, 0));
  requireVectorsEqual(x.cross(Vector(5, 0, 0)), Vector(0, 0, 0));
}

// The result is at a right angle to both vectors: its dot product with each is 0.
TEST_CASE("Vector cross is at a right angle to both vectors", "[vector]") {
  Vector a(1, 2, 3);
  Vector b(4, 5, 6);
  Vector c = a.cross(b);

  REQUIRE_THAT(c.dot(a), WithinAbs(0.0, tolerance));
  REQUIRE_THAT(c.dot(b), WithinAbs(0.0, tolerance));
}

// The 3-4-5 triangle, and 1-2-2 (1 + 4 + 4 = 9).
TEST_CASE("Vector length", "[vector]") {
  REQUIRE_THAT(Vector(3, 4, 0).length(), WithinAbs(5.0, tolerance));
  REQUIRE_THAT(Vector(1, 2, 2).length(), WithinAbs(3.0, tolerance));
}

// (0, 3, 4) has length 5, so its normalised vector is (0, 3/5, 4/5) = (0, 0.6, 0.8).
TEST_CASE("Vector normalised", "[vector]") {
  Vector normalised = Vector(0, 3, 4).normalised();

  requireVectorsEqual(normalised, Vector(0, 0.6, 0.8));
  REQUIRE_THAT(normalised.length(), WithinAbs(1.0, tolerance));
}

// (3, 4, 0) has length 5, so its normalised vector is (3/5, 4/5, 0) = (0.6, 0.8, 0).
TEST_CASE("Vector normalised of (3, 4, 0) is (3/5, 4/5, 0)", "[vector]") {
  Vector normalised = Vector(3, 4, 0).normalised();

  requireVectorsEqual(normalised, Vector(3.0 / 5, 4.0 / 5, 0));
  REQUIRE_THAT(normalised.length(), WithinAbs(1.0, tolerance));
}

// A point of a ray is O + t * D. With O = (0, 0, -1) and D = (0, 0, 1):
// t = 5 gives (0, 0, 4), the front of our sphere, and t = 15 gives (0, 0, 14), the back.
TEST_CASE("Ray equation O + t * D", "[ray]") {
  Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

  requireVectorsEqual(ray.origin() + 5.0 * ray.direction(), Vector(0, 0, 4));
  requireVectorsEqual(ray.origin() + ray.direction() * 15.0, Vector(0, 0, 14));
}

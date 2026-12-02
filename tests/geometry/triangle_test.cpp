#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>
#include <stdexcept>

#include "raytracer/colour/colour.hpp"
#include "raytracer/geometry/hit.hpp"
#include "raytracer/geometry/ray.hpp"
#include "raytracer/geometry/shape.hpp"
#include "raytracer/geometry/triangle.hpp"
#include "raytracer/material/flat_shader.hpp"
#include "raytracer/math/vector.hpp"
#include "test_helpers.hpp"

using Catch::Matchers::WithinAbs;
using raytracer::Colour;
using raytracer::FlatShader;
using raytracer::Ray;
using raytracer::Shape;
using raytracer::Triangle;
using raytracer::Vector;

// The triangle of these tests lies in the plane z = z0, with a right angle at A:
//   A = (0, 0, z0)     B = (0, 4, z0)     C = (4, 0, z0)
// A point of the triangle is A + u * (B - A) + v * (C - A), with u >= 0, v >= 0 and u + v <= 1.
// Here B - A = (0, 4, 0) and C - A = (4, 0, 0), so the point (x, y) has v = x / 4 and u = y / 4.
//
// The normal comes from the order of the corners: (B - A) x (C - A) = (0, 4, 0) x (4, 0, 0)
// = (0, 0, -16), which is (0, 0, -1) once it is made 1 long. It faces the camera of our scenes,
// at a negative z.
namespace {

// A triangle with a green material.
Triangle greenTriangle(const Vector& a, const Vector& b, const Vector& c) {
  return Triangle(a, b, c, std::make_shared<FlatShader>(Colour(0, 1, 0)));
}

// The triangle described above, in the plane z = 5.
Triangle triangleAtFive() { return greenTriangle(Vector(0, 0, 5), Vector(0, 4, 5), Vector(4, 0, 5)); }

}  // namespace

// The ray (1, 1, -1) + t * (0, 0, 1) goes straight ahead and meets the plane z = 5 at t = 6, at
// the point (1, 1, 5). There u = 1 / 4 and v = 1 / 4, so u + v = 1 / 2: inside the triangle.
//   Moller-Trumbore: p = D x (C - A) = (0, 4, 0)        det = (B - A) . p = 16
//   s = O - A = (1, 1, -6)    u = s . p / det = 4 / 16
//   q = s x (B - A) = (24, 0, 4)    v = D . q / det = 4 / 16    t = (C - A) . q / det = 96 / 16
TEST_CASE("Triangle: the ray (1,1,-1) + t * (0,0,1) hits it at t = 6", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE_THAT(hit->t(), WithinAbs(6, tolerance));
  requireVectorsEqual(hit->point(), Vector(1, 1, 5));
  requireVectorsEqual(hit->normal(), Vector(0, 0, -1));
}

// The hit carries the material of the triangle.
TEST_CASE("Triangle: the hit carries the material of the triangle", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE(&hit->material() == &triangle.material());
  requireColoursEqual(hit->material().shade(ray, *hit, Vector(0, 0, -5)), Colour(0, 1, 0));
}

// Like Sphere, a triangle works for any length of the direction: (0, 0, 2) goes twice as far at
// each step, so t is 3 instead of 6, and the point is the same.
TEST_CASE("Triangle: a longer direction gives a smaller t and the same point", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(1, 1, -1), Vector(0, 0, 2));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE_THAT(hit->t(), WithinAbs(3, tolerance));
  requireVectorsEqual(hit->point(), Vector(1, 1, 5));
}

// The point (2, 2, 5) is on the edge from B to C: u = 1 / 2 and v = 1 / 2, so u + v = 1. A point on
// the edge belongs to the triangle, so that two triangles that share an edge leave no gap.
//   p = (0, 4, 0)   det = 16   s = (2, 2, -6)   u = 8 / 16   q = (24, 0, 8)   v = 8 / 16   t = 6
TEST_CASE("Triangle: a ray through the edge from B to C hits it", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(2, 2, -1), Vector(0, 0, 1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE_THAT(hit->t(), WithinAbs(6, tolerance));
  requireVectorsEqual(hit->point(), Vector(2, 2, 5));
}

// The point (3, 3, 5) is in the plane of the triangle but outside it: u = 3 / 4 and v = 3 / 4, so
// u + v = 3 / 2, more than 1.
TEST_CASE("Triangle: a ray beyond the edge from B to C misses it", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(3, 3, -1), Vector(0, 0, 1));

  REQUIRE_FALSE(triangle.hit(ray).has_value());
}

// The point (-1, 1, 5) has v = -1 / 4: below 0, so it is on the other side of the edge from A to B.
// The point (1, -1, 5) has u = -1 / 4: it is on the other side of the edge from A to C.
TEST_CASE("Triangle: a ray beyond the edges at A misses it", "[triangle]") {
  Triangle triangle = triangleAtFive();

  REQUIRE_FALSE(triangle.hit(Ray(Vector(-1, 1, -1), Vector(0, 0, 1))).has_value());
  REQUIRE_FALSE(triangle.hit(Ray(Vector(1, -1, -1), Vector(0, 0, 1))).has_value());
}

// The same triangle in the plane z = -5, behind the origin (0, 0, -1) of the ray: t would be -4.
TEST_CASE("Triangle: a triangle behind the ray is missed", "[triangle]") {
  Triangle triangle = greenTriangle(Vector(0, 0, -5), Vector(0, 4, -5), Vector(4, 0, -5));
  Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));

  REQUIRE_FALSE(triangle.hit(ray).has_value());
}

// A ray that runs along the plane of the triangle never reaches it: the direction (1, 0, 0) is at
// a right angle to the normal, and p = D x (C - A) = (1, 0, 0) x (4, 0, 0) = (0, 0, 0), so
// det = 0 and we can't divide by it.
TEST_CASE("Triangle: a ray parallel to the triangle misses it", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(1, 1, -1), Vector(1, 0, 0));

  REQUIRE_FALSE(triangle.hit(ray).has_value());
}

// The ray comes from behind the triangle, from (1, 1, 10) towards -z: it hits at t = 5. The normal
// is the one of the triangle, (0, 0, -1), also from this side: it does not turn round.
TEST_CASE("Triangle: a ray from behind hits it, with the normal of the corners", "[triangle]") {
  Triangle triangle = triangleAtFive();
  Ray ray(Vector(1, 1, 10), Vector(0, 0, -1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE_THAT(hit->t(), WithinAbs(5, tolerance));
  requireVectorsEqual(hit->point(), Vector(1, 1, 5));
  requireVectorsEqual(hit->normal(), Vector(0, 0, -1));
}

// The order of the corners decides the side of the normal: A, C, B is the same triangle, and
// (C - A) x (B - A) = (4, 0, 0) x (0, 4, 0) = (0, 0, 16), so the normal is (0, 0, 1).
TEST_CASE("Triangle: the order of the corners gives the side of the normal", "[triangle]") {
  Triangle triangle = greenTriangle(Vector(0, 0, 5), Vector(4, 0, 5), Vector(0, 4, 5));
  Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  requireVectorsEqual(hit->normal(), Vector(0, 0, 1));
}

// The tilted triangle A = (0, 0, 0), B = (0, 3, 4), C = (4, 0, 0): it contains the x axis and
// leans over, 3-4-5. B - A = (0, 3, 4) and C - A = (4, 0, 0), so
//   (B - A) x (C - A) = (3 * 0 - 4 * 0, 4 * 4 - 0 * 0, 0 * 0 - 3 * 4) = (0, 16, -12),
// which is 20 long: the normal is (0, 0.8, -0.6).
// The plane contains the x axis and B, so z = 4 / 3 * y. The ray (1, 0.75, -1) + t * (0, 0, 1)
// has y = 0.75, so it meets the plane at z = 1: t = 1 - (-1) = 2, and the point is (1, 0.75, 1).
// There u = 0.75 / 3 = 1 / 4 and v = 1 / 4: inside the triangle.
//   p = D x (C - A) = (0, 4, 0)    det = (B - A) . p = 12    s = (1, 0.75, -1)    u = 3 / 12
//   q = s x (B - A) = (6, -4, 3)    v = D . q / det = 3 / 12    t = (C - A) . q / det = 24 / 12
TEST_CASE("Triangle: a tilted triangle gives its normal and its hit", "[triangle]") {
  Triangle triangle = greenTriangle(Vector(0, 0, 0), Vector(0, 3, 4), Vector(4, 0, 0));
  Ray ray(Vector(1, 0.75, -1), Vector(0, 0, 1));

  auto hit = triangle.hit(ray);

  REQUIRE(hit.has_value());
  REQUIRE_THAT(hit->t(), WithinAbs(2, tolerance));
  requireVectorsEqual(hit->point(), Vector(1, 0.75, 1));
  requireVectorsEqual(hit->normal(), Vector(0, 0.8, -0.6));
}

// Three corners on one line make no triangle: it has no area and no normal, and no ray hits it.
// Here A, B and C are on the line y = 0, z = 5, so p = D x (C - A) = (0, 2, 0) is at a right angle
// to B - A = (1, 0, 0), and det = 0.
TEST_CASE("Triangle: corners on one line make a triangle that no ray hits", "[triangle]") {
  Triangle line = greenTriangle(Vector(0, 0, 5), Vector(1, 0, 5), Vector(2, 0, 5));

  REQUIRE_FALSE(line.hit(Ray(Vector(1, 0, -1), Vector(0, 0, 1))).has_value());
}

// A Triangle is a Shape: a scene can hold it without knowing its type.
TEST_CASE("Triangle can be used through a Shape reference", "[triangle]") {
  Triangle triangle = triangleAtFive();
  const Shape& shape = triangle;

  REQUIRE(shape.hit(Ray(Vector(1, 1, -1), Vector(0, 0, 1))).has_value());
}

// Like Sphere, a triangle that has no material could not be shaded: it is refused.
TEST_CASE("Triangle without a material is refused", "[triangle]") {
  REQUIRE_THROWS_AS(Triangle(Vector(0, 0, 5), Vector(0, 4, 5), Vector(4, 0, 5), nullptr),
                    std::invalid_argument);
}

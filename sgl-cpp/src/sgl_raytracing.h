/**
 * @file sgl_raytracing.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#ifndef SGL_RAYTRACING_H
#define SGL_RAYTRACING_H

#include "sgl_math.h"
#include <cmath>
#include <memory>
#include <optional>
#include <stdio.h>
#include <vector>

#define MAX_DEPTH 9
#define E 0.01f

struct Ray {
	Vector origin;
	Vector direction;
	float tMin = 0.001f;
	float tMax = std::numeric_limits<float>::max();
};

struct PointLight {
	Vector position;
	Vector intensity; // RGB
};

static int globalIdentifier = 0;

class Material {
  public:
	float r;
	float g;
	float b;
	float kd;
	float ks; // reflection
	float shine;
	float T;   // refraction
	float ior; // snells law

	// emmisive
	float c0, c1, c2;
	bool isEmmisiveMat;

	int identifier;

	Material()
	    : r(1), g(1), b(1), kd(1), ks(0), shine(0), T(0), ior(1), c0(0), c1(0),
	      c2(0), isEmmisiveMat(false) {}

	Material(float r, float g, float b, float kd, float ks, float shine,
	         float T, float ior)
	    : r(r), g(g), b(b), kd(kd), ks(ks), shine(shine), T(T), ior(ior),
	      c0(0.0f), c1(0.0f), c2(0.0f), isEmmisiveMat(false) {}

	Material(float r, float g, float b, float c0, float c1, float c2)
	    : r(r), g(g), b(b), kd(0.0f), ks(0.0f), shine(0.0f), T(0.0f), ior(0.0f),
	      c0(c0), c1(c1), c2(c2), isEmmisiveMat(true) {}

	bool isReflective() const { return ks > 0; }

	bool isRefractive() const { return T > 0; }

	bool isEmmisive() const { return isEmmisiveMat; }
};

struct Hit {
	float t;
	Vector point;  // in worldCoords
	Vector normal; // surface normal at point
	const Material* material;
};

class Object {
  protected:
	Material material;

  public:
	Object(const Material& mat) : material(mat) {}

	virtual ~Object() {}

	virtual std::optional<Hit> intersect(const Ray& ray) const = 0;
	virtual Vector getNormal(const Vector& point) const = 0;

	Material* getMaterial() { return &material; }
};

class Sphere : public Object {
  public:
	Vector center;
	float radius;
	float radiusSq;

	Sphere(const Vector& center, float radius, Material material)
	    : Object(material), center(center), radius(radius),
	      radiusSq(radius * radius) {}

	Vector getNormal(const Vector& point) const override {
		return (point - center).normalize();
	}

	virtual std::optional<Hit> intersect(const Ray& ray) const override {
		Vector L = ray.origin - center;
		float a = dot(ray.direction, ray.direction);
		float b = 2 * dot(ray.direction, L);
		float c = dot(L, L) - radiusSq;

		float Det = b * b - 4 * a * c;

		float final_t = -1.0f;

		if (Det < 0) {
			return std::nullopt;
		} else if (Det == 0) {
			float t = -b / (2 * a);
			if (t > 0) {
				final_t = t;
			} else {
				return std::nullopt;
			}
		} else {
			float t1 = (-b + std::sqrt(Det)) / (2 * a);
			float t2 = (-b - std::sqrt(Det)) / (2 * a);

			// now we want to find the smallest t greater than 0
			if (t1 > 0 && t2 > 0) {
				final_t = std::min(t1, t2);
			} else if (t1 > 0) {
				final_t = t1;
			} else if (t2 > 0) {
				final_t = t2;
			} else {
				return std::nullopt;
			}
		}

		Hit hit;
		hit.t = final_t;
		hit.point = ray.origin + (ray.direction * final_t);
		hit.point.w = 1.0f;
		hit.normal = getNormal(hit.point);
		hit.material = &material;

		return hit;
	}
};

class Triangle : public Object {
  private:
	Vector normal;

  public:
	Vector v0, v1, v2;
	Triangle(const Vector& v0, const Vector& v1, const Vector& v2,
	         const Material& mat)
	    : Object(mat), v0(v0), v1(v1), v2(v2) {
		Vector edge1 = v1 - v0;
		Vector edge2 = v2 - v0;
		normal = edge1.cross(edge2).normalize();
	}

	Vector getNormal(const Vector& point) const override { return normal; }

	virtual std::optional<Hit> intersect(const Ray& ray) const override {
		if (dot(normal, ray.direction) > 0.0f) { // backface culling
			return std::nullopt;
		}

		const float EPSILON = 1e-6f;

		float d = dot(normal, ray.direction);
		// Ray is parallel to triangle plane
		if (std::abs(d) < EPSILON)
			return std::nullopt;

		float t = dot(normal, v0 - ray.origin) / d;
		// Intersection is behind the ray origin
		if (t < 0)
			return std::nullopt;

		Vector P = ray.origin + (ray.direction * t);

		// Edge 0
		Vector edge0 = v1 - v0;
		Vector vp0 = P - v0;
		Vector C = edge0.cross(vp0);
		if (dot(normal, C) < 0)
			return std::nullopt;

		// Edge 1
		Vector edge1 = v2 - v1;
		Vector vp1 = P - v1;
		C = edge1.cross(vp1);
		if (dot(normal, C) < 0)
			return std::nullopt;

		// Edge 2
		Vector edge2 = v0 - v2;
		Vector vp2 = P - v2;
		C = edge2.cross(vp2);
		if (dot(normal, C) < 0)
			return std::nullopt;

		Hit hit;
		hit.t = t;
		hit.point = P;
		hit.point.w = 1.0f;
		hit.normal = normal;
		hit.material = &material;

		return hit;
	}
};

#endif // SGL_RAYTRACING_H
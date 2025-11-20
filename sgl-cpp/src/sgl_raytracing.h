#include "sgl_math.h"
#include <cmath>
#include <memory>

struct Ray {
	Vector origin;
	Vector direction;
};

struct PointLight {
	Vector position;
	Vector intensity; // RGB
};

class Material {
  public:
	float r;
	float g;
	float b;
	float kd;
	float ks;
	float shine;
	float T;
	float ior;

	Material() : r(1), g(1), b(1), kd(1), ks(0), shine(0), T(0), ior(1) {}

	Material(float r, float g, float b, float kd, float ks, float shine,
	         float T, float ior)
	    : r(r), g(g), b(b), kd(kd), ks(ks), shine(shine), T(T), ior(ior) {}
};

class Object {
  protected:
	Material material;

  public:
	Object(const Material& mat) : material(mat) {}

	virtual ~Object() {}

	virtual float intersect(const Ray& ray) const = 0;
	virtual Vector getNormal(const Vector& point) const = 0;

	Material* getMaterial() { return &material; }
};

class Sphere : public Object {
  private:
	Vector center;
	float radius;
	float radiusSq;

  public:
	Sphere(const Vector& center, float radius, Material material)
	    : Object(material), center(center), radius(radius),
	      radiusSq(radius * radius) {}

	Vector getNormal(const Vector& point) const override {
		return (point - center).normalize();
	}

	virtual float intersect(const Ray& ray) const override {
		Vector L = ray.origin - center;
		float a = dot(ray.direction, ray.direction);
		float b = 2 * dot(ray.direction, L);
		float c = dot(L, L) - radiusSq;

		float Det = b * b - 4 * a * c;

		if (Det < 0) {
			return -1;
		} else if (Det == 0) {
			float t = -b / (2 * a);
			if (t > 0) {
				return t;
			} else {
				return -1;
			}
		} else {
			float t1 = (-b + std::sqrt(Det)) / (2 * a);
			float t2 = (-b - std::sqrt(Det)) / (2 * a);

			// now we want to find the smallest t greater than 0
			if (t1 > 0 && t2 > 0) {
				return std::min(t1, t2);
			} else if (t1 > 0) {
				return t1;
			} else if (t2 > 0) {
				return t2;
			} else {
				return -1;
			}
		}

		return -1;
	}
};

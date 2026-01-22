/**
 * @file cuda_intersections.cu
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include "cuda_helpers.h"
#include "float3_helpers.hpp"

static __constant__ float EPSILON = 1e-3f;

__device__ bool intersectAABB(float3 rayOrigin, float3 rayDir, float3 boxMin,
                              float3 boxMax, float& tMin, float& tMax) {
	float3 invDir =
	    make_float3(1.0f / rayDir.x, 1.0f / rayDir.y, 1.0f / rayDir.z);
	float3 t0 = make_float3((boxMin.x - rayOrigin.x) * invDir.x,
	                        (boxMin.y - rayOrigin.y) * invDir.y,
	                        (boxMin.z - rayOrigin.z) * invDir.z);
	float3 t1 = make_float3((boxMax.x - rayOrigin.x) * invDir.x,
	                        (boxMax.y - rayOrigin.y) * invDir.y,
	                        (boxMax.z - rayOrigin.z) * invDir.z);

	float3 tmin_v =
	    make_float3(fminf(t0.x, t1.x), fminf(t0.y, t1.y), fminf(t0.z, t1.z));
	float3 tmax_v =
	    make_float3(fmaxf(t0.x, t1.x), fmaxf(t0.y, t1.y), fmaxf(t0.z, t1.z));

	tMin = fmaxf(tmin_v.x, fmaxf(tmin_v.y, tmin_v.z));
	tMax = fminf(tmax_v.x, fminf(tmax_v.y, tmax_v.z));

	return tMax >= tMin && tMax > 0;
}

// generated with Gemini. Previously used the geometric triangle intersection
__device__ void intersectTriangle(TriangleGPU* tri, float3 direction,
                                  float3 origin, float* tHit,
                                  int* hitMaterialIdx) {
	float3 edge1 = tri->v1 - tri->v0;
	float3 edge2 = tri->v2 - tri->v0;
	float3 pvec = cross(direction, edge2);
	float det = dot(edge1, pvec);

	// If determinant is near zero, ray is parallel to triangle
	if (det > -EPSILON && det < EPSILON) {
		*tHit = -1.0f;
		return;
	}

	float invDet = 1.0f / det;
	float3 tvec = origin - tri->v0;
	float u = dot(tvec, pvec) * invDet;
	if (u < 0.0f || u > 1.0f) {
		*tHit = -1.0f;
		return;
	}

	float3 qvec = cross(tvec, edge1);
	float v = dot(direction, qvec) * invDet;
	if (v < 0.0f || u + v > 1.0f) {
		*tHit = -1.0f;
		return;
	}

	float t = dot(edge2, qvec) * invDet;
	if (t < EPSILON) {
		*tHit = -1.0f;
		return;
	}

	*tHit = t;
	*hitMaterialIdx = tri->materialIdx;
}

__device__ void intersectSphere(SphereGPU* sphere, float3 direction,
                                float3 origin, float* tHit,
                                int* hitMaterialIdx) {
	float3 L = origin - sphere->center;
	float a = dot(direction, direction);
	float b = 2 * dot(direction, L);
	float c = dot(L, L) - sphere->radius * sphere->radius;

	float Det = b * b - 4 * a * c;
	float sqrtDet = sqrtf(Det);

	float final_t = -1.0f;

	if (Det < 0) {
		*tHit = -1.0f;
		return;

	} else if (Det == 0) {
		float t = -b / (2 * a);
		if (t > 0) {
			final_t = t;

		} else {
			*tHit = -1.0f;
			return;
		}

	} else {
		float t1 = (-b + sqrtDet) / (2 * a);
		float t2 = (-b - sqrtDet) / (2 * a);

		// now we want to find the smallest t greater than 0
		if (t1 > 0 && t2 > 0) {
			final_t = fminf(t1, t2);

		} else if (t1 > 0) {
			final_t = t1;

		} else if (t2 > 0) {
			final_t = t2;

		} else {
			*tHit = -1.0f;
			return;
		}
	}

	*tHit = final_t;
	*hitMaterialIdx = sphere->materialIdx;
}

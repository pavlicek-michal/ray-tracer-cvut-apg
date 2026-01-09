#pragma once

#include <cuda_runtime.h>

struct AABB {
	float3 min, max;
};

struct TriangleGPU {
	float3 v0, v1, v2;
	float3 normal;
	int materialIdx;
};

struct SphereGPU {
	float3 center;
	float radius;
	int materialIdx;
};

struct MaterialGPU {
	float r, g, b;
	float kd, ks, shine, T, ior;
	float c0, c1, c2;
	int identifier;
};

struct PointLightGPU {
	float3 position;
	float3 intensity;
};

__device__ __host__ inline float get_component(float3 v, int axis) {
	if (axis == 0)
		return v.x;
	if (axis == 1)
		return v.y;
	return v.z;
}
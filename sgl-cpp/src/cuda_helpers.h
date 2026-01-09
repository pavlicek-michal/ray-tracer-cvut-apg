/**
 * @file cuda_common.h
 * @brief Common structs and functions used throughout the CUDA code.
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include <cuda_runtime.h>

/**
 * @struct AABB
 * @brief Axis-Aligned Bounding Box.
 */
struct AABB {
	float3 min; ///< Minimum corner of the bounding box
	float3 max; ///< Maximum corner of the bounding box
};

/**
 * @struct TriangleGPU
 * @brief GPU-optimized triangle representation
 */
struct TriangleGPU {
	float3 v0, v1, v2; ///< Vertices of the triangle
	float3 normal;     ///< Calculated normal of the triangle
	int materialIdx;   ///< the idx of the material this triangle uses
};

/**
 * @struct SphereGPU
 * @brief GPU-optimized sphere representation
 */
struct SphereGPU {
	float3 center;   ///< center of the sphere
	float radius;    ///< radius of the sphere
	int materialIdx; ///< the idx of the material this sphere uses
};

/**
 * @struct MaterialGPU
 * @brief GPU-optimized material representation
 */
struct MaterialGPU {
	float r, g, b;
	float kd, ks, shine, T, ior;
	float c0, c1, c2;
	int identifier;
};

/**
 * @struct PointLightGPU
 * @brief GPU-optimized point light representation
 */
struct PointLightGPU {
	float3 position;
	float3 intensity;
};

// kd tree traversals
struct RestartStackEntry {
	int idx;
	float tMax;
};

struct TraversalStackEntry {
	int nodeIdx;
	float tMin;
	float tMax;
};

__device__ __host__ inline float get_component(float3 v, int axis) {
	if (axis == 0)
		return v.x;
	if (axis == 1)
		return v.y;
	return v.z;
}
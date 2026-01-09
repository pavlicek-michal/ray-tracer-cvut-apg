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
	float r, g, b;               ///< Base color components
	float kd, ks, shine, T, ior; ///< Material properties
	float c0, c1, c2;            ///< Coefficients for advanced materials
	int identifier;              ///< Material type idx
};

/**
 * @struct PointLightGPU
 * @brief GPU-optimized point light representation
 */
struct PointLightGPU {
	float3 position;  ///< Position of the light
	float3 intensity; ///< Intensity/color of the light
};

/**
 * @struct RestartStackEntry
 * @brief Entry for the restart stack used in kd-restart traversal algorithm.
 */
struct RestartStackEntry {
	int idx;    ///< Node index
	float tMax; ///< Maximum t value for the ray segment
};

/**
 * @struct TraversalStackEntry
 * @brief Entry for the traversal stack used in stack-based traversal
 * algorithms.
 */
struct TraversalStackEntry {
	int nodeIdx; ///< Node index
	float tMin;  ///< Minimum t value for the ray segment
	float tMax;  ///< Maximum t value for the ray segment
};

/**
 * @brief Get the component of a float3 vector based on the specified axis.
 * @param v The float3 vector.
 * @param axis The axis index (0 for x, 1 for y, 2 for z).
 * @return The component of the vector corresponding to the specified axis.
 */
__device__ __host__ inline float get_component(float3 v, int axis) {
	if (axis == 0)
		return v.x;
	if (axis == 1)
		return v.y;
	return v.z;
}
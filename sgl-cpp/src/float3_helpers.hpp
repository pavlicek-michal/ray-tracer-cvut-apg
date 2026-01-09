/**
 * @file float3_helpers.h
 * @brief Helper functions and operators for float3 type.
 * @author Gemini (gemini.google.com)
 */

#ifndef SGL_MATH_H
#define SGL_MATH_H

#include <cmath>
#include <cuda_runtime.h>

// Addition
__host__ __device__ inline float3 operator+(const float3& a, const float3& b) {
	return make_float3(a.x + b.x, a.y + b.y, a.z + b.z);
}

// Subtraction
__host__ __device__ inline float3 operator-(const float3& a, const float3& b) {
	return make_float3(a.x - b.x, a.y - b.y, a.z - b.z);
}

// Multiplication by scalar
__host__ __device__ inline float3 operator*(const float3& a, float s) {
	return make_float3(a.x * s, a.y * s, a.z * s);
}

// Multiplication by scalar (reverse)
__host__ __device__ inline float3 operator*(float s, const float3& a) {
	return make_float3(a.x * s, a.y * s, a.z * s);
}

// Dot Product
__host__ __device__ inline float dot(const float3& a, const float3& b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Cross Product
__host__ __device__ inline float3 cross(const float3& a, const float3& b) {
	return make_float3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
	                   a.x * b.y - a.y * b.x);
}

// length
__host__ __device__ inline float length(const float3& v) {
	return std::sqrt(dot(v, v));
}

// negate
__host__ __device__ inline float3 operator-(const float3& v) {
	return make_float3(-v.x, -v.y, -v.z);
}

// reflect
__host__ __device__ inline float3 reflect(const float3& vec,
                                          const float3& normal) {
	float dotProduct = dot(vec, normal);
	return make_float3(2 * dotProduct * normal.x - vec.x,
	                   2 * dotProduct * normal.y - vec.y,
	                   2 * dotProduct * normal.z - vec.z);
}

// normalize
__host__ __device__ inline float3 normalize(const float3& v) {
	float len = length(v);
	if (len > 0) {
		return make_float3(v.x / len, v.y / len, v.z / len);
	} else {
		return make_float3(0.0f, 0.0f, 0.0f);
	}
}

#endif
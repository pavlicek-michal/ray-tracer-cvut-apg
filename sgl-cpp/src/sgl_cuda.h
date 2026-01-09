#ifndef SGL_CUDA_H
#define SGL_CUDA_H

#include "cuda_helpers.h"
#include "kd_tree.h"
#include "sgl.h"
#include "sgl_context.h"
#include "sgl_math.h"
#include "sgl_raytracing.h"

#include <cuda_runtime.h>
#include <vector>

extern float3 clearColorGPU;

static const int KD_STACK_SIZE = 24;
static const int KD_SHORT_STACK_SIZE = 4;

struct RestartStackEntry {
	int idx;
	float tMax;
};

struct TraversalStackEntry {
	int nodeIdx;
	float tMin;
	float tMax;
};

TriangleGPU createTriangleGPU(Vector v0, Vector v1, Vector v2, int materialIdx);
SphereGPU createSphereGPU(Vector center, float radius, int materialIdx);
PointLightGPU createPointLightGPU(PointLight& light);
MaterialGPU createMaterialGPU(const Material& mat);

void cudaRayTracing(const std::vector<std::unique_ptr<Object>>& objects,
                    const std::vector<Material>& materials,
                    const std::vector<PointLight>& lights, SGLContext& ctx,
                    float* colorBuffer, int width, int height,
                    Matrix& inverseMV, Vector& cameraPos, KDStrategy KDstrat);

void launchKernels(float* colorBuffer, int width, int height,
                   TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
                   int numSpheres, MaterialGPU* materials, int numMaterials,
                   PointLightGPU* pointLights, int numPointLights,
                   float* inverseMVPData, float3 cameraPos, AABB sceneAABB,
                   KDStrategy KDstrat);

// CUDA
// intersections
__device__ bool intersectAABB(float3 rayOrigin, float3 rayDir, float3 boxMin,
                              float3 boxMax, float& tMin, float& tMax);
__device__ void intersectTriangle(TriangleGPU* tri, float3 direction,
                                  float3 origin, float* tHit,
                                  int* hitMaterialIdx);

// traversals
__device__ void stackTraverse(float3 rayOrigin, float3 rayDir, KDNode* kdNodes,
                              TriangleGPU* triangles, int* triangleIndices,
                              float& outDistance, int& outMaterialIdx,
                              float3& outNormal, float3 sceneMin,
                              float3 sceneMax);

__device__ void restartTraverse(float3 rayOrigin, float3 rayDir,
                                KDNode* kdNodes, TriangleGPU* triangles,
                                int* triangleIndices, float& outDistance,
                                int& outMaterialIdx, float3& outNormal,
                                float3 sceneMin, float3 sceneMax);

__device__ void shortStackTraverse(float3 rayOrigin, float3 rayDir,
                                   KDNode* kdNodes, TriangleGPU* triangles,
                                   int* triangleIndices, float& outDistance,
                                   int& outMaterialIdx, float3& outNormal,
                                   float3 sceneMin, float3 sceneMax);

// raytracing
__device__ void phongGPU(float3 surfacePoint, float3 surfaceNormal,
                         MaterialGPU* material, float3 cameraPosition,
                         PointLightGPU* lights, int numLights,
                         TriangleGPU* triangles, int numTriangles,
                         SphereGPU* spheres, int numSpheres, float* r, float* g,
                         float* b);

__global__ void raytraceKernel(float* colorBuffer, int width, int height,
                               TriangleGPU* triangles, int numTriangles,
                               SphereGPU* spheres, int numSpheres,
                               MaterialGPU* materials, int numMaterials,
                               PointLightGPU* pointLights, int numPointLights,
                               float3 clearColor, float* inverseMVPData,
                               float3 cameraPos, KDNode* kdNodes,
                               int numKDNodes, int* triangleIndices,
                               int numTriangleIndices, float3 sceneMin,
                               float3 sceneMax, KDStrategy KDstrat);

#endif
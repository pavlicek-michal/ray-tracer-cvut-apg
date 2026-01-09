#pragma once

#include "cuda_helpers.h"

#include "sgl.h"
#include "sgl_context.h"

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
#ifndef SGL_CUDA_H
#define SGL_CUDA_H

#include "sgl.h"
#include "sgl_context.h"
#include "sgl_math.h"
#include "sgl_raytracing.h"

#include <cuda_runtime.h>
#include <vector>

extern float3 clearColorGPU;

__device__ __host__ float get_component(float3 v, int axis);

static const int KD_STACK_SIZE = 24;
static const int KD_SHORT_STACK_SIZE = 4;
struct StackEntry {
	int idx;
	float tMax;
};

struct KDStack {
	int nodeIdx;
	float tMin;
	float tMax;
};

struct AABB {
	float3 min, max;
};

struct TriangleGPU {
	float3 v0, v1, v2;
	float3 normal;
	int materialIdx;
};

TriangleGPU makeTriangleGPU(Vector v0, Vector v1, Vector v2, int materialIdx);

struct SphereGPU {
	float3 center;
	float radius;
	int materialIdx;
};

SphereGPU makeSphereGPU(Vector center, float radius, int materialIdx);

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
PointLightGPU createPointLightGPU(PointLight& light);

MaterialGPU createMaterialGPU(const Material& mat);

bool isEmissiveMaterialGPU(const MaterialGPU& mat);
bool isReflectiveMaterialGPU(const MaterialGPU& mat);
bool isRefractiveMaterialGPU(const MaterialGPU& mat);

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

#endif
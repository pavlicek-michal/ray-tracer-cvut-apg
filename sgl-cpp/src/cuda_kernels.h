/**
 * @file cuda_kernels.h
 * @brief Header file for CUDA raytracing kernels and related functions.
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#ifndef SGL_CUDA_H
#define SGL_CUDA_H

#include "cuda_helpers.h"
#include "cuda_interface.h"
#include "kd_tree.h"
#include "sgl.h"
#include "sgl_context.h"
#include "sgl_math.h"
#include "sgl_raytracing.h"

#include <cuda_runtime.h>
#include <vector>

extern float3 clearColorGPU; ///< Clear color for the GPU renderer

static const int KD_STACK_SIZE = 24; ///<  Stack size for KD-tree traversal
static const int KD_SHORT_STACK_SIZE =
    4; ///< Short stack size for KD-tree traversal

/**
 * @brief Creates a GPU-optimized triangle representation.
 * @param v0 First vertex of the triangle.
 * @param v1 Second vertex of the triangle.
 * @param v2 Third vertex of the triangle.
 * @param materialIdx Index of the material used by the triangle.
 * @return A TriangleGPU struct representing the triangle.
 */
TriangleGPU createTriangleGPU(Vector v0, Vector v1, Vector v2, int materialIdx);

/**
 * @brief Creates a GPU-optimized sphere representation.
 * @param center Center of the sphere.
 * @param radius Radius of the sphere.
 * @param materialIdx Index of the material used by the sphere.
 * @return A SphereGPU struct representing the sphere.
 */
SphereGPU createSphereGPU(Vector center, float radius, int materialIdx);

/**
 * @brief Creates a GPU-optimized material representation.
 * @param mat The Material object to convert.
 * @return A MaterialGPU struct representing the material.
 */
PointLightGPU createPointLightGPU(PointLight& light);

/**
 * @brief Creates a GPU-optimized point light representation.
 * @param light The PointLight object to convert.
 * @return A PointLightGPU struct representing the point light.
 */
MaterialGPU createMaterialGPU(const Material& mat);

// ---- INTERSECTIONS
/**
 * @brief Intersects a ray with an Axis-Aligned Bounding Box (AABB).
 * @param rayOrigin Origin of the ray.
 * @param rayDir Direction of the ray.
 * @param boxMin Minimum corner of the AABB.
 * @param boxMax Maximum corner of the AABB.
 * @param tMin Output parameter for the minimum intersection distance.
 * @param tMax Output parameter for the maximum intersection distance.
 * @return True if the ray intersects the AABB, false otherwise.
 */
__device__ bool intersectAABB(float3 rayOrigin, float3 rayDir, float3 boxMin,
                              float3 boxMax, float& tMin, float& tMax);

/**
 * @brief Intersects a ray with a triangle using the Möller–Trumbore algorithm.
 * @param tri Pointer to the TriangleGPU to intersect with.
 * @param direction Direction of the ray.
 * @param origin Origin of the ray.
 * @param tHit Output parameter for the intersection distance.
 * @param hitMaterialIdx Output parameter for the material index of the hit
 * triangle.
 */
__device__ void intersectTriangle(TriangleGPU* tri, float3 direction,
                                  float3 origin, float* tHit,
                                  int* hitMaterialIdx);

// --- TRAVERSALS

/**
 * @brief Traverses the KD-tree using a standard stack-based approach.
 * @param rayOrigin Origin of the ray.
 * @param rayDir Direction of the ray.
 * @param kdNodes Pointer to the KD-tree nodes.
 * @param triangles Pointer to the triangle data.
 * @param triangleIndices Pointer to the triangle indices.
 * @param outDistance Output parameter for the intersection distance.
 * @param outMaterialIdx Output parameter for the material index of the hit
 * object.
 * @param outNormal Output parameter for the normal at the intersection point.
 * @param sceneMin Minimum corner of the scene bounding box.
 * @param sceneMax Maximum corner of the scene bounding box.
 */
__device__ void stackTraverse(float3 rayOrigin, float3 rayDir, KDNode* kdNodes,
                              TriangleGPU* triangles, int* triangleIndices,
                              float& outDistance, int& outMaterialIdx,
                              float3& outNormal, float3 sceneMin,
                              float3 sceneMax, int& steps);

/**
 * @brief Traverses the KD-tree using the restart stack algorithm.
 * @param rayOrigin Origin of the ray.
 * @param rayDir Direction of the ray.
 * @param kdNodes Pointer to the KD-tree nodes.
 * @param triangles Pointer to the triangle data.
 * @param triangleIndices Pointer to the triangle indices.
 * @param outDistance Output parameter for the intersection distance.
 * @param outMaterialIdx Output parameter for the material index of the hit
 * object.
 * @param outNormal Output parameter for the normal at the intersection point.
 * @param sceneMin Minimum corner of the scene bounding box.
 * @param sceneMax Maximum corner of the scene bounding box.
 */
__device__ void restartTraverse(float3 rayOrigin, float3 rayDir,
                                KDNode* kdNodes, TriangleGPU* triangles,
                                int* triangleIndices, float& outDistance,
                                int& outMaterialIdx, float3& outNormal,
                                float3 sceneMin, float3 sceneMax, int& steps);

/**
 * @brief Traverses the KD-tree using a short stack optimization.
 * @param rayOrigin Origin of the ray.
 * @param rayDir Direction of the ray.
 * @param kdNodes Pointer to the KD-tree nodes.
 * @param triangles Pointer to the triangle data.
 * @param triangleIndices Pointer to the triangle indices.
 * @param outDistance Output parameter for the intersection distance.
 * @param outMaterialIdx Output parameter for the material index of the hit
 * object.
 * @param outNormal Output parameter for the normal at the intersection point.
 * @param sceneMin Minimum corner of the scene bounding box.
 * @param sceneMax Maximum corner of the scene bounding box.
 */
__device__ void shortStackTraverse(float3 rayOrigin, float3 rayDir,
                                   KDNode* kdNodes, TriangleGPU* triangles,
                                   int* triangleIndices, float& outDistance,
                                   int& outMaterialIdx, float3& outNormal,
                                   float3 sceneMin, float3 sceneMax,
                                   int& steps);

// --- SHADING

/**
 * @brief Computes Phong shading for a surface point.
 * @param surfacePoint The point on the surface being shaded.
 * @param surfaceNormal The normal at the surface point.
 * @param material Pointer to the material properties.
 * @param cameraPosition Position of the camera.
 * @param lights Pointer to the array of point lights.
 * @param numLights Number of point lights.
 * @param triangles Pointer to the triangle data.
 * @param numTriangles Number of triangles.
 * @param spheres Pointer to the sphere data.
 * @param numSpheres Number of spheres.
 * @param kdNodes Pointer to the KD-tree nodes.
 * @param triangleIndices Pointer to the triangle indices.
 * @param sceneMin Minimum corner of the scene bounding box.
 * @param sceneMax Maximum corner of the scene bounding box.
 * @param KDstrat The KD-tree traversal strategy to use.
 * @param r Output parameter for the red color component.
 * @param g Output parameter for the green color component.
 * @param b Output parameter for the blue color component.
 */
template <KDStrategy Strat>
__device__ void
phongGPU(float3 surfacePoint, float3 surfaceNormal, MaterialGPU* material,
         float3 cameraPosition, PointLightGPU* lights, int numLights,
         TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
         int numSpheres, KDNode* kdNodes, int* triangleIndices, float3 sceneMin,
         float3 sceneMax, KDStrategy KDstrat, float* r, float* g, float* b,
         int& steps);

/**
 * @brief Main CUDA kernel for raytracing.
 * @param colorBuffer Pointer to the output color buffer.
 * @param width Width of the output image.
 * @param height Height of the output image.
 * @param triangles Pointer to the triangle data.
 * @param numTriangles Number of triangles.
 * @param spheres Pointer to the sphere data.
 * @param numSpheres Number of spheres.
 * @param materials Pointer to the material data.
 * @param numMaterials Number of materials.
 * @param pointLights Pointer to the point light data.
 * @param numPointLights Number of point lights.
 * @param clearColor Clear color for the background.
 * @param inverseMVPData Pointer to the inverse Model-View-Projection matrix
 * data.
 * @param cameraPos Position of the camera.
 * @param kdNodes Pointer to the KD-tree nodes.
 * @param numKDNodes Number of KD-tree nodes.
 * @param triangleIndices Pointer to the triangle indices.
 * @param numTriangleIndices Number of triangle indices.
 * @param sceneMin Minimum corner of the scene bounding box.
 * @param sceneMax Maximum corner of the scene bounding box.
 */
template <KDStrategy Strat>
__global__ void raytraceKernel(
    float* colorBuffer, int width, int height, TriangleGPU* triangles,
    int numTriangles, SphereGPU* spheres, int numSpheres,
    MaterialGPU* materials, int numMaterials, PointLightGPU* pointLights,
    int numPointLights, float3 clearColor, float* inverseMVPData,
    float3 cameraPos, KDNode* kdNodes, int numKDNodes, int* triangleIndices,
    int numTriangleIndices, float3 sceneMin, float3 sceneMax, int* statsBuffer);

#endif
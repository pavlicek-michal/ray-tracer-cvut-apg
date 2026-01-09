/**
 * @file cuda_interface.h
 * @brief CUDA interface for ray tracing functions. Starts CUDA kernels and
 * manages data transfer between host and device.
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include "cuda_helpers.h"

#include "sgl.h"
#include "sgl_context.h"

/**
 * @brief Main function that starts the CUDA ray tracing process.
 *
 * @param objects Vector of unique pointers to scene objects.
 * @param materials Vector of materials used in the scene.
 * @param lights Vector of point lights in the scene.
 * @param ctx Reference to the SGLContext containing rendering context.
 * @param colorBuffer Pointer to the color buffer where results will be stored.
 * @param width Width of the rendering context.
 * @param height Height of the rendering context.
 * @param inverseMV Inverse model-view matrix.
 * @param cameraPos Position of the camera in the scene.
 * @param KDstrat KD-Tree strategy to use for acceleration structure.
 */
void cudaRayTracing(const std::vector<std::unique_ptr<Object>>& objects,
                    const std::vector<Material>& materials,
                    const std::vector<PointLight>& lights, SGLContext& ctx,
                    float* colorBuffer, int width, int height,
                    Matrix& inverseMV, Vector& cameraPos, KDStrategy KDstrat);

/**
 * @brief Launches CUDA kernels for ray tracing.
 *
 * @param colorBuffer Pointer to the color buffer where results will be stored.
 * @param width Width of the rendering context.
 * @param height Height of the rendering context.
 * @param triangles Pointer to array of triangles in GPU format.
 * @param numTriangles Number of triangles.
 * @param spheres Pointer to array of spheres in GPU format.
 * @param numSpheres Number of spheres.
 * @param materials Pointer to array of materials in GPU format.
 * @param numMaterials Number of materials.
 * @param pointLights Pointer to array of point lights in GPU format.
 * @param numPointLights Number of point lights.
 * @param inverseMVPData Pointer to inverse MVP matrix data.
 * @param cameraPos Position of the camera in the scene.
 * @param sceneAABB Axis-aligned bounding box of the scene.
 * @param KDstrat KD-Tree strategy to use for acceleration structure.
 */
void launchKernels(float* colorBuffer, int width, int height,
                   TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
                   int numSpheres, MaterialGPU* materials, int numMaterials,
                   PointLightGPU* pointLights, int numPointLights,
                   float* inverseMVPData, float3 cameraPos, AABB sceneAABB,
                   KDStrategy KDstrat);
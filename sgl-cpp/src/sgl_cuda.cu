#include <cstdio>
#include <iostream>
#include "sgl_cuda.h"

// The Kernel: Runs on the GPU
__global__ void hello_kernel() {
    int tid = threadIdx.x;
    printf("Hello from GPU thread %d!\n", tid);
}

// The Launcher: Standard C++ function that standard C++ can call
void prepare_cuda(
    const std::vector<std::unique_ptr<Object>>& objects, 
    const std::vector<Material>& materials, 
    SGLContext& ctx) 
{
    std::cout << "Transforming scene to GPU format..." << std::endl;

    // Launch: 1 block, 4 threads
    hello_kernel<<<1, 4>>>();
    
    // Crucial: Wait for GPU to finish before returning to CPU
    cudaDeviceSynchronize();
}

TriangleGPU makeTriangleGPU(float3 v0, float3 v1, float3 v2, int materialIdx) {
    TriangleGPU tri;
    tri.v0 = v0;
    tri.v1 = v1;
    tri.v2 = v2;
    tri.materialIdx = materialIdx;
    return tri;
}

TriangleGPU makeTriangleGPU(Vector v0, Vector v1, Vector v2, int materialIdx) {
    TriangleGPU tri;
    tri.v0 = make_float3(v0.x, v0.y, v0.z);
    tri.v1 = make_float3(v1.x, v1.y, v1.z);
    tri.v2 = make_float3(v2.x, v2.y, v2.z);
    tri.materialIdx = materialIdx;
    return tri;
}

MaterialGPU createMaterialGPU(float r, float g, float b, float kd, float ks,
                              float shine, float T, float ior) {
    MaterialGPU mat;
    mat.r = r;
    mat.g = g;
    mat.b = b;
    mat.kd = kd;
    mat.ks = ks;
    mat.shine = shine;
    mat.T = T;
    mat.ior = ior;
    mat.identifier = 0;

    return mat;
}

MaterialGPU createEmissiveMaterialGPU(float r, float g, float b,
                                      float c0, float c1, float c2) {
    MaterialGPU mat;
    mat.r = r;
    mat.g = g;
    mat.b = b;
    mat.kd = 0.0f;
    mat.ks = 0.0f;
    mat.shine = 0.0f;
    mat.T = 0.0f;
    mat.ior = 1.0f;
    mat.c0 = c0;
    mat.c1 = c1;
    mat.c2 = c2;
    mat.identifier = 0;
    
    return mat;
}

bool isEmissiveMaterialGPU(const MaterialGPU& mat) {
    return (mat.c0 != 0.0f || mat.c1 != 0.0f || mat.c2 != 0.0f);
}

bool isReflectiveMaterialGPU(const MaterialGPU& mat) {
    return (mat.ks > 0.0f);
}

bool isRefractiveMaterialGPU(const MaterialGPU& mat) {
    return (mat.T > 0.0f);
}

#include "float3_helpers.hpp"
#include "sgl_cuda.h"
#include <cstdio>
#include <iostream>

__device__ void intersect(TriangleGPU* tri, MaterialGPU* materials,
                          float3 direction, float3 origin, float* tHit,
                          int* hitMaterialIdx) {
	// Backface culling
	/* if (dot(tri->normal, direction) > 0.0f) {
	    *tHit = -1.0f;
	    return;
	} */

	const float EPSILON = 1e-6f;

	float d = dot(tri->normal, direction);
	// Ray is parallel to triangle plane
	if (fabsf(d) < EPSILON) {
		*tHit = -1.0f;
		return;
	}

	float t = dot(tri->normal, tri->v0 - origin) / d;
	// Intersection is behind the ray origin
	if (t < 0) {
		*tHit = -1.0f;
		return;
	}

	float3 P = origin + (direction * t);

	// Edge 0
	float3 edge0 = tri->v1 - tri->v0;
	float3 vp0 = P - tri->v0;
	float3 C = cross(edge0, vp0);
	if (dot(tri->normal, C) < 0) {
		*tHit = -1.0f;
		return;
	}

	// Edge 1
	float3 edge1 = tri->v2 - tri->v1;
	float3 vp1 = P - tri->v1;
	C = cross(edge1, vp1);
	if (dot(tri->normal, C) < 0) {
		*tHit = -1.0f;
		return;
	}

	// Edge 2
	float3 edge2 = tri->v0 - tri->v2;
	float3 vp2 = P - tri->v2;
	C = cross(edge2, vp2);
	if (dot(tri->normal, C) < 0) {
		*tHit = -1.0f;
		return;
	}

	*tHit = t;
	*hitMaterialIdx = tri->materialIdx;
}

__global__ void raytraceKernel(float* colorBuffer, int width, int height,
                               TriangleGPU* triangles, int numTriangles,
                               MaterialGPU* materials, int numMaterials,
                               float* inverseMVPData, float3 cameraPos) {
	int x = blockIdx.x * blockDim.x + threadIdx.x;
	int y = blockIdx.y * blockDim.y + threadIdx.y;

	if (x >= width || y >= height)
		return;

	float ndcX = (float)x / (float)width * 2.0f - 1.0f;
	float ndcY = (float)y / (float)height * 2.0f - 1.0f;

	float3 ndc = make_float3(ndcX, ndcY, -1.0f);
	float3 pixelWorldPos =
	    make_float3(inverseMVPData[0] * ndc.x + inverseMVPData[4] * ndc.y +
	                    inverseMVPData[8] * ndc.z + inverseMVPData[12] * 1.0f,
	                inverseMVPData[1] * ndc.x + inverseMVPData[5] * ndc.y +
	                    inverseMVPData[9] * ndc.z + inverseMVPData[13] * 1.0f,
	                inverseMVPData[2] * ndc.x + inverseMVPData[6] * ndc.y +
	                    inverseMVPData[10] * ndc.z + inverseMVPData[14] * 1.0f);

	float wOut = inverseMVPData[3] * ndc.x + inverseMVPData[7] * ndc.y +
	             inverseMVPData[11] * ndc.z + inverseMVPData[15] * 1.0f;

	pixelWorldPos.x /= wOut;
	pixelWorldPos.y /= wOut;
	pixelWorldPos.z /= wOut;

	if (x == 256) {
		printf("Pixel (256,256) world pos: (%f, %f, %f) and w is %f\n",
		       pixelWorldPos.x, pixelWorldPos.y, pixelWorldPos.z, wOut);
	}

	float3 dir = make_float3(pixelWorldPos.x - cameraPos.x,
	                         pixelWorldPos.y - cameraPos.y,
	                         pixelWorldPos.z - cameraPos.z);

	// normalize
	float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
	dir.x /= len;
	dir.y /= len;
	dir.z /= len;

	float closestHit = 1e20f;
	int hitMaterialIdx = -1;
	for (int i = 0; i < numTriangles; ++i) {
		float tHit;
		int materialIdx;
		intersect(&triangles[i], materials, dir, cameraPos, &tHit,
		          &materialIdx);
		if (tHit > 0 && tHit < closestHit) {
			closestHit = tHit;
			hitMaterialIdx = materialIdx;
		}
	}

	int pixelIndex = (y * width + x) * 3;

	if (hitMaterialIdx >= 0) {
		MaterialGPU mat = materials[hitMaterialIdx];
		colorBuffer[pixelIndex + 0] = mat.r * mat.kd;
		colorBuffer[pixelIndex + 1] = mat.g * mat.kd;
		colorBuffer[pixelIndex + 2] = mat.b * mat.kd;
	} else {
		// Background color
		colorBuffer[pixelIndex + 0] = 1.0f;
		colorBuffer[pixelIndex + 1] = 0.0f;
		colorBuffer[pixelIndex + 2] = 0.88f;
	}
}

void cudaRayTracing(const std::vector<std::unique_ptr<Object>>& objects,
                    const std::vector<Material>& materials, SGLContext& ctx,
                    float* colorBuffer, int width, int height,
                    Matrix& inverseMVP, Vector& cameraPos) {
	// prepare data to be GPU-friendly

	// materials from std::vector to array of MaterialGPU
	int numMaterials = materials.size();
	std::vector<MaterialGPU> gpuMaterials;
	for (size_t i = 0; i < materials.size(); ++i) {
		gpuMaterials.push_back(createMaterialGPU(materials[i]));
	}

	// triangles from std::vector to array of TriangleGPU
	int numTriangles = 0;
	std::vector<TriangleGPU> gpuTris;
	for (size_t i = 0; i < objects.size(); ++i) {
		Triangle* tri = dynamic_cast<Triangle*>(objects[i].get());
		if (tri) {
			gpuTris.push_back(makeTriangleGPU(tri->v0, tri->v1, tri->v2,
			                                  tri->getMaterial()->identifier));
			numTriangles++;
		}
	}

	// inverse model-view matrix to float4x4
	float inverseMVPData[16];
	std::copy(inverseMVP.getPointer(), inverseMVP.getPointer() + 16,
	          inverseMVPData);

	// camera position to float3
	float3 cameraPosGPU = make_float3(cameraPos.x, cameraPos.y, cameraPos.z);

	launchKernels(colorBuffer, width, height, gpuTris.data(), numTriangles,
	              gpuMaterials.data(), numMaterials, inverseMVPData,
	              cameraPosGPU);
}

void launchKernels(float* colorBuffer, int width, int height,
                   TriangleGPU* triangles, int numTriangles,
                   MaterialGPU* materials, int numMaterials,
                   float* inverseMVPData, float3 cameraPos) {
	// cudaMalloc the necessary data and cudaMemcpy to device
	TriangleGPU* d_triangles;
	size_t triSize = numTriangles * sizeof(TriangleGPU);
	cudaMalloc(&d_triangles, triSize);
	cudaMemcpy(d_triangles, triangles, triSize, cudaMemcpyHostToDevice);

	MaterialGPU* d_materials;
	size_t matSize = numMaterials * sizeof(MaterialGPU);
	cudaMalloc(&d_materials, matSize);
	cudaMemcpy(d_materials, materials, matSize, cudaMemcpyHostToDevice);

	float* d_ColorBuffer;
	size_t colorBufferSize = width * height * 3 * sizeof(float);
	cudaMalloc(&d_ColorBuffer, colorBufferSize);
	cudaMemcpy(d_ColorBuffer, colorBuffer, colorBufferSize,
	           cudaMemcpyHostToDevice);

	float* d_inverseMVPData;
	size_t matrixSize = 16 * sizeof(float);
	cudaMalloc(&d_inverseMVPData, matrixSize);
	cudaMemcpy(d_inverseMVPData, inverseMVPData, matrixSize,
	           cudaMemcpyHostToDevice);

	// size is always 512x512
	dim3 blockSize(16, 16);
	dim3 gridSize((width + blockSize.x - 1) / blockSize.x,
	              (height + blockSize.y - 1) / blockSize.y);

	// print out all the data
	printf("Launching raytraceKernel with gridSize (%d, %d) and blockSize (%d, "
	       "%d)\n",
	       gridSize.x, gridSize.y, blockSize.x, blockSize.y);

	for (int i = 0; i < numMaterials; ++i) {
		MaterialGPU mat;
		cudaMemcpy(&mat, &d_materials[i], sizeof(MaterialGPU),
		           cudaMemcpyDeviceToHost);
		printf("Material %d: r=%f, g=%f, b=%f, kd=%f, ks=%f, shine=%f, T=%f, "
		       "ior=%f, c0=%f, c1=%f, c2=%f\n",
		       i, mat.r, mat.g, mat.b, mat.kd, mat.ks, mat.shine, mat.T,
		       mat.ior, mat.c0, mat.c1, mat.c2);
	}
	for (int i = 0; i < numTriangles; ++i) {
		TriangleGPU tri;
		cudaMemcpy(&tri, &d_triangles[i], sizeof(TriangleGPU),
		           cudaMemcpyDeviceToHost);
		printf("Triangle %d: v0=(%f, %f, %f), v1=(%f, %f, %f), v2=(%f, %f, "
		       "%f), materialIdx=%d, normal=(%f, %f, %f)\n",
		       i, tri.v0.x, tri.v0.y, tri.v0.z, tri.v1.x, tri.v1.y, tri.v1.z,
		       tri.v2.x, tri.v2.y, tri.v2.z, tri.materialIdx, tri.normal.x,
		       tri.normal.y, tri.normal.z);
	}

	// call the kernel
	raytraceKernel<<<gridSize, blockSize>>>(
	    d_ColorBuffer, width, height, d_triangles, numTriangles, d_materials,
	    numMaterials, d_inverseMVPData, cameraPos);

	// copy results back
	cudaMemcpy(colorBuffer, d_ColorBuffer, colorBufferSize,
	           cudaMemcpyDeviceToHost);

	// free allocated device memory
	cudaFree(d_triangles);
	cudaFree(d_materials);
	cudaFree(d_inverseMVPData);
	cudaFree(d_ColorBuffer);
}

MaterialGPU createMaterialGPU(const Material& mat) {
	MaterialGPU gpuMat;
	gpuMat.r = mat.r;
	gpuMat.g = mat.g;
	gpuMat.b = mat.b;
	gpuMat.kd = mat.kd;
	gpuMat.ks = mat.ks;
	gpuMat.shine = mat.shine;
	gpuMat.T = mat.T;
	gpuMat.ior = mat.ior;
	gpuMat.c0 = mat.c0;
	gpuMat.c1 = mat.c1;
	gpuMat.c2 = mat.c2;
	gpuMat.identifier = mat.identifier;
	return gpuMat;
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

	float3 edge1 = tri.v1 - tri.v0;
	float3 edge2 = tri.v2 - tri.v0;
	float3 n = cross(edge1, edge2);

	float len = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
	tri.normal = make_float3(n.x / len, n.y / len, n.z / len);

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

MaterialGPU createEmissiveMaterialGPU(float r, float g, float b, float c0,
                                      float c1, float c2) {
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

bool isReflectiveMaterialGPU(const MaterialGPU& mat) { return (mat.ks > 0.0f); }

bool isRefractiveMaterialGPU(const MaterialGPU& mat) { return (mat.T > 0.0f); }

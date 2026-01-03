#include "float3_helpers.hpp"
#include "sgl_cuda.h"
#include <cstdio>
#include <iostream>

__device__ void phongGPU(float3 surfacePoint, float3 surfaceNormal,
                         MaterialGPU* material, float3 cameraPosition,
                         PointLightGPU* lights, int numLights, float* r,
                         float* g, float* b) {
	float3 viewDirection = normalize(cameraPosition - surfacePoint);

	for (int i = 0; i < numLights; ++i) {
		PointLightGPU light = lights[i];

		/*
		// shadow rays
		// calculate if the light is visible from the surface point
		bool visible = true;
		float3 surfaceToLight = light.position - surfacePoint;
		float lightDistance = length(surfaceToLight);
		float3 lightDir = normalize(surfaceToLight);

		Ray shadowRay = {};
		shadowRay.origin = surfacePoint + lightDir * 0.001f;
		shadowRay.direction = lightDir;
		for (auto& object : ctx.objects) {
		    std::optional<Hit> currentHit = object->intersect(shadowRay);

		    if (!currentHit)
		        continue;

		    if (currentHit->material == material) {
		        continue;
		    }

		    if (currentHit && currentHit->t > E &&
		        currentHit->t < (lightDistance - E)) {
		        visible = false;
		        break;
		    }
		}

		if (!visible)
		    continue;
		*/

		float3 lightDirection = normalize(light.position - surfacePoint);
		float nDotL = dot(surfaceNormal, lightDirection);
		float3 reflectDirection =
		    normalize(surfaceNormal * (2.0f * nDotL) - lightDirection);

		// Diffuse
		float diffuseFactor = fmaxf(0.0f, nDotL);
		*r += (light.intensity.x * material->kd * material->r * diffuseFactor);
		*g += (light.intensity.y * material->kd * material->g * diffuseFactor);
		*b += (light.intensity.z * material->kd * material->b * diffuseFactor);

		// Specular
		float rDotV = dot(reflectDirection, viewDirection);
		float specularFactor = std::pow(fmaxf(0.0f, rDotV), material->shine);
		*r += light.intensity.x * material->ks * specularFactor;
		*g += light.intensity.y * material->ks * specularFactor;
		*b += light.intensity.z * material->ks * specularFactor;
	}
}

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
                               PointLightGPU* pointLights, int numPointLights,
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
	float3 hitPoint;
	float3 normal;
	for (int i = 0; i < numTriangles; ++i) {
		float tHit;
		int materialIdx;
		intersect(&triangles[i], materials, dir, cameraPos, &tHit,
		          &materialIdx);
		if (tHit > 0 && tHit < closestHit) {
			closestHit = tHit;
			hitMaterialIdx = materialIdx;
			hitPoint = cameraPos + dir * tHit;
			normal = triangles[i].normal;
		}
	}

	int pixelIndex = (y * width + x) * 3;

	if (hitMaterialIdx >= 0) {
		MaterialGPU mat = materials[hitMaterialIdx];
		// phong
		float r = 0.0f, g = 0.0f, b = 0.0f;
		phongGPU(hitPoint, normal, &mat, cameraPos, pointLights, numPointLights,
		         &r, &g, &b);

		colorBuffer[pixelIndex + 0] = r;
		colorBuffer[pixelIndex + 1] = g;
		colorBuffer[pixelIndex + 2] = b;
	} else {
		// Background color
		colorBuffer[pixelIndex + 0] = 0.0f;
		colorBuffer[pixelIndex + 1] = 0.0f;
		colorBuffer[pixelIndex + 2] = 0.0f;
	}
}

void cudaRayTracing(const std::vector<std::unique_ptr<Object>>& objects,
                    const std::vector<Material>& materials,
                    const std::vector<PointLight>& lights, SGLContext& ctx,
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

	// point lights
	int numPointLights = lights.size();
	std::vector<PointLightGPU> gpuPointLights;
	for (size_t i = 0; i < lights.size(); ++i) {
		PointLightGPU pl =
		    createPointLightGPU(const_cast<PointLight&>(lights[i]));
		gpuPointLights.push_back(pl);
	}

	// inverse model-view matrix to float4x4
	float inverseMVPData[16];
	std::copy(inverseMVP.getPointer(), inverseMVP.getPointer() + 16,
	          inverseMVPData);

	// camera position to float3
	float3 cameraPosGPU = make_float3(cameraPos.x, cameraPos.y, cameraPos.z);

	launchKernels(colorBuffer, width, height, gpuTris.data(), numTriangles,
	              gpuMaterials.data(), numMaterials, gpuPointLights.data(),
	              numPointLights, inverseMVPData, cameraPosGPU);
}

void launchKernels(float* colorBuffer, int width, int height,
                   TriangleGPU* triangles, int numTriangles,
                   MaterialGPU* materials, int numMaterials,
                   PointLightGPU* pointLights, int numPointLights,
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

	PointLightGPU* d_pointLights;
	size_t lightSize = numPointLights * sizeof(PointLightGPU);
	cudaMalloc(&d_pointLights, lightSize);
	cudaMemcpy(d_pointLights, pointLights, lightSize, cudaMemcpyHostToDevice);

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

	// call the kernel
	raytraceKernel<<<gridSize, blockSize>>>(
	    d_ColorBuffer, width, height, d_triangles, numTriangles, d_materials,
	    numMaterials, d_pointLights, numPointLights, d_inverseMVPData,
	    cameraPos);

	// copy results back
	cudaMemcpy(colorBuffer, d_ColorBuffer, colorBufferSize,
	           cudaMemcpyDeviceToHost);

	// free allocated device memory
	cudaFree(d_triangles);
	cudaFree(d_materials);
	cudaFree(d_pointLights);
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

PointLightGPU createPointLightGPU(PointLight& light) {
	PointLightGPU lightGPU;
	lightGPU.position =
	    make_float3(light.position.x, light.position.y, light.position.z);
	lightGPU.intensity =
	    make_float3(light.intensity.x, light.intensity.y, light.intensity.z);
	return lightGPU;
}

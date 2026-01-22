/**
 * @file sgl_cuda.cu
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include <cstdio>
#include <iostream>

#include "config.h"
#include "cuda_intersections.cu"
#include "cuda_kernels.h"
#include "float3_helpers.hpp"
#include "kd_tree.h"

float3 clearColorGPU = make_float3(0.0f, 0.0f, 0.0f);

__constant__ GlobalConfig kConfig;
void uploadConfigToGPU(const GlobalConfig& cpuConfig) {
	cudaError_t err =
	    cudaMemcpyToSymbol(kConfig, &cpuConfig, sizeof(GlobalConfig));
	if (err != cudaSuccess) {
		std::cerr << "CUDA Config Upload Error: " << cudaGetErrorString(err)
		          << std::endl;
	}
}

// kd tree data
std::vector<KDNode> kdNodes;
int numNodes = 0;
std::vector<int> triangleIndices;
int numTriangleIndices = 0;

__device__ float3 stepsToHeatmap(int steps) {
	// 0 = Blue, 50 = Green, 100+ = Red
	float val = (float)steps / 100.0f;

	float r = fmaxf(0.0f, val - 1.0f);
	float g = fmaxf(0.0f, 1.0f - fabsf(val - 1.0f));
	float b = fmaxf(0.0f, 1.0f - val);
	return make_float3(r, g, b);
}

__device__ void stackTraverse(float3 rayOrigin, float3 rayDir, KDNode* kdNodes,
                              TriangleGPU* triangles, int* triangleIndices,
                              float& outDistance, int& outMaterialIdx,
                              float3& outNormal, float3 sceneMin,
                              float3 sceneMax, int& steps) {
	float tMin, tMax;
	if (!intersectAABB(rayOrigin, rayDir, sceneMin, sceneMax, tMin, tMax)) {
		outDistance = 1e20f;
		outMaterialIdx = -1;
		return;
	}

	tMin = fmaxf(tMin, 0.0f);

	TraversalStackEntry stack[KD_STACK_SIZE];
	int stackPtr = 0;
	int currNodeIdx = 0;

	outMaterialIdx = -1;

	while (true) {
		steps++;

		if (tMin > outDistance)
			break;

		KDNode& currNode = kdNodes[currNodeIdx];

		int axis = currNode.axis;
		float splitPos = currNode.split;

		// check for leaf
		if (axis == 3) {
			// for each triangle in the leaf
			bool foundTriangle = false;
			for (int i = 0; i < currNode.triangleCount; i++) {
				int triIdx = triangleIndices[currNode.triangleStart + i];
				float t;
				int mIdx;
				intersectTriangle(&triangles[triIdx], rayDir, rayOrigin, &t,
				                  &mIdx);
				if (t > EPSILON && t < outDistance) {
					outDistance = t;
					outMaterialIdx = mIdx;
					outNormal = triangles[triIdx].normal;

					if (t < tMax)
						foundTriangle = true;
				}
			}
			if (foundTriangle) {
				break;
			}

			if (stackPtr > 0) {
				stackPtr--;
				currNodeIdx = stack[stackPtr].nodeIdx;
				tMin = stack[stackPtr].tMin;
				tMax = stack[stackPtr].tMax;
				continue;

			} else
				break;

		} else {
			float rd = get_component(rayDir, axis);
			float tSplit = (splitPos - get_component(rayOrigin, axis)) /
			               (rd == 0.0f ? 1e20f : rd);

			int near, far;
			float originVal = get_component(rayOrigin, axis);

			bool isLeftSide =
			    (originVal < splitPos) || (originVal == splitPos && rd < 0.0f);

			if (isLeftSide) {
				near = currNode.leftChild;
				far = currNode.rightChild;
			} else {
				near = currNode.rightChild;
				far = currNode.leftChild;
			}

			if (tSplit >= tMax || tSplit <= 1e-4f) {
				currNodeIdx = near;

			} else if (tSplit <= tMin) {
				currNodeIdx = far;

			} else {
				stack[stackPtr++] = {far, tSplit, tMax};
				currNodeIdx = near;
				tMax = tSplit;
			}
		}
	}
}

__device__ void restartTraverse(float3 rayOrigin, float3 rayDir,
                                KDNode* kdNodes, TriangleGPU* triangles,
                                int* triangleIndices, float& outDistance,
                                int& outMaterialIdx, float3& outNormal,
                                float3 sceneMin, float3 sceneMax, int& steps) {
	outDistance = 1e20f;
	outMaterialIdx = -1;

	float tEnter, tLeave;
	if (!intersectAABB(rayOrigin, rayDir, sceneMin, sceneMax, tEnter, tLeave)) {
		return;
	}

	tEnter = fmaxf(tEnter, 0.0f);

	int currNodeIdx = 0;

	float tCurrent = tEnter;
	float tNodeMax = tLeave;
	while (tCurrent < tLeave) {
		steps++;

		KDNode& currNode = kdNodes[currNodeIdx];
		short axis = currNode.axis;

		if (axis == 3) {
			// leaf
			float closestHit = 1e20f;
			int bestTriIdx = -1;
			int bestMatIdx = -1;
			for (int i = 0; i < currNode.triangleCount; i++) {
				int triIdx = triangleIndices[currNode.triangleStart + i];
				float hit;
				int hitMaterial;
				intersectTriangle(&triangles[triIdx], rayDir, rayOrigin, &hit,
				                  &hitMaterial);
				if (hit < closestHit && hit >= tCurrent - EPSILON &&
				    hit <= tNodeMax + EPSILON) {
					closestHit = hit;
					bestMatIdx = triangles[triIdx].materialIdx;
					bestTriIdx = triIdx;
				}
			}

			if (bestTriIdx != -1 && closestHit < tNodeMax + EPSILON) {
				outDistance = closestHit;
				outMaterialIdx = bestMatIdx;
				outNormal = triangles[bestTriIdx].normal;
				return;
			} else {
				currNodeIdx = 0;
				tCurrent = tNodeMax;
				tNodeMax = tLeave;
			}
		} else {
			float rayDirAxis = get_component(rayDir, axis);
			float tSplit =
			    (currNode.split - get_component(rayOrigin, axis)) / rayDirAxis;

			int near =
			    (rayDirAxis >= 0) ? currNode.leftChild : currNode.rightChild;
			int far =
			    (rayDirAxis >= 0) ? currNode.rightChild : currNode.leftChild;

			if (tSplit >= tNodeMax) {
				currNodeIdx = near;
			} else if (tSplit <= tCurrent) {
				currNodeIdx = far;
			} else {
				currNodeIdx = near;
				tNodeMax = tSplit;
			}
		}
	}
}

__device__ void shortStackTraverse(float3 rayOrigin, float3 rayDir,
                                   KDNode* kdNodes, TriangleGPU* triangles,
                                   int* triangleIndices, float& outDistance,
                                   int& outMaterialIdx, float3& outNormal,
                                   float3 sceneMin, float3 sceneMax,
                                   int& steps) {
	outDistance = 1e20f;
	outMaterialIdx = -1;

	float tEnter, tLeave;
	if (!intersectAABB(rayOrigin, rayDir, sceneMin, sceneMax, tEnter, tLeave)) {
		return;
	}

	float tMin = fmaxf(tEnter, 0.0f);
	float tMax = tLeave;

	RestartStackEntry stack[KD_SHORT_STACK_SIZE];
	int stackPointer = 0;

	int currNodeIdx = 0;
	while (tMin < tLeave) {
		steps++;

		KDNode& currNode = kdNodes[currNodeIdx];
		short axis = currNode.axis;

		if (axis == 3) {
			// leaf
			float closestHit = 1e20f;
			int bestTriIdx = -1;
			int bestMatIdx = -1;
			for (int i = 0; i < currNode.triangleCount; i++) {
				int triIdx = triangleIndices[currNode.triangleStart + i];
				float hit;
				int hitMaterial;
				intersectTriangle(&triangles[triIdx], rayDir, rayOrigin, &hit,
				                  &hitMaterial);
				if (hit < closestHit && hit > EPSILON &&
				    hit <= tMax + EPSILON) {
					closestHit = hit;
					bestMatIdx = triangles[triIdx].materialIdx;
					bestTriIdx = triIdx;
				}
			}

			if (bestTriIdx != -1 && closestHit < tMax + EPSILON) {
				outDistance = closestHit;
				outMaterialIdx = bestMatIdx;
				outNormal = triangles[bestTriIdx].normal;
				return;
			}

			tMin = tMax;
			if (stackPointer > 0) {
				RestartStackEntry& se = stack[--stackPointer];
				currNodeIdx = se.idx;
				tMax = se.tMax;
			} else {
				if (tMin >= tLeave)
					break;
				currNodeIdx = 0;
				tMax = tLeave;
			}
		} else {
			float rayDirAxis = get_component(rayDir, axis);
			float tSplit =
			    (currNode.split - get_component(rayOrigin, axis)) / rayDirAxis;

			int near =
			    (rayDirAxis >= 0) ? currNode.leftChild : currNode.rightChild;
			int far =
			    (rayDirAxis >= 0) ? currNode.rightChild : currNode.leftChild;

			if (tSplit >= tMax) {
				currNodeIdx = near;
			} else if (tSplit <= tMin) {
				currNodeIdx = far;
			} else {
				// update stack
				if (stackPointer < KD_SHORT_STACK_SIZE) {
					// there is space
					stack[stackPointer++] = {far, tMax};
				} else {
					// there is no space
					for (int i = 1; i < KD_SHORT_STACK_SIZE; i++) {
						stack[i - 1] = stack[i];
					}
					stack[KD_SHORT_STACK_SIZE - 1] = {far, tMax};
				}

				currNodeIdx = near;
				tMax = tSplit;
			}
		}
	}
}

template <KDStrategy Strat>
__device__ void
phongGPU(float3 surfacePoint, float3 surfaceNormal, MaterialGPU* material,
         float3 cameraPosition, PointLightGPU* lights, int numLights,
         TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
         int numSpheres, KDNode* kdNodes, int* triangleIndices, float3 sceneMin,
         float3 sceneMax, float* r, float* g, float* b, int& steps) {
	float3 viewDirection = normalize(cameraPosition - surfacePoint);

	for (int i = 0; i < numLights; ++i) {
		PointLightGPU light = lights[i];

		// shadow rays: calculate if the light is visible from the surface point
		bool visible = true;
		float3 surfaceToLight = light.position - surfacePoint;
		float lightDistance = length(surfaceToLight);
		float3 lightDir = normalize(surfaceToLight);

		float3 shadowOrigin = surfacePoint + surfaceNormal * EPSILON;
		float3 direction = lightDir;

		if constexpr (Strat == KDStrategy::None) {
			for (int j = 0; j < numTriangles; ++j) {
				TriangleGPU* triangle = &triangles[j];

				float currentT;
				int currentMaterialIdx;
				intersectTriangle(triangle, direction, shadowOrigin, &currentT,
				                  &currentMaterialIdx);

				if (currentT < 0)
					continue;

				if (currentT > EPSILON &&
				    currentT < (lightDistance - EPSILON)) {
					visible = false;
					break;
				}
			}
		} else {
			float hitDist = 1e20f;
			int hitMat = -1;
			float3 hitNorm;

			if constexpr (Strat == KDStrategy::Stack) {
				stackTraverse(shadowOrigin, lightDir, kdNodes, triangles,
				              triangleIndices, hitDist, hitMat, hitNorm,
				              sceneMin, sceneMax, steps);
			} else if constexpr (Strat == KDStrategy::Restart) {
				restartTraverse(shadowOrigin, lightDir, kdNodes, triangles,
				                triangleIndices, hitDist, hitMat, hitNorm,
				                sceneMin, sceneMax, steps);
			} else if constexpr (Strat == KDStrategy::ShortStack) {
				shortStackTraverse(shadowOrigin, lightDir, kdNodes, triangles,
				                   triangleIndices, hitDist, hitMat, hitNorm,
				                   sceneMin, sceneMax, steps);
			}

			if (hitMat != -1 && hitDist < lightDistance - EPSILON) {
				visible = false;
			}
		}

		if (!visible) {
			continue;
		}

		for (int j = 0; j < numSpheres; ++j) {
			SphereGPU* sphere = &spheres[j];

			float currentT;
			int currentMaterialIdx;
			intersectSphere(sphere, direction, shadowOrigin, &currentT,
			                &currentMaterialIdx);

			if (currentT < 0)
				continue;

			if (currentT > EPSILON && currentT < (lightDistance - EPSILON)) {
				visible = false;
				break;
			}
		}

		if (!visible) {
			continue;
		}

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
		float specularFactor = powf(fmaxf(0.0f, rDotV), material->shine);
		*r += light.intensity.x * material->ks * specularFactor;
		*g += light.intensity.y * material->ks * specularFactor;
		*b += light.intensity.z * material->ks * specularFactor;
	}
}

template <KDStrategy Strat>
__global__ void
raytraceKernel(float* colorBuffer, int width, int height,
               TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
               int numSpheres, MaterialGPU* materials, int numMaterials,
               PointLightGPU* pointLights, int numPointLights,
               float3 clearColor, float* inverseMVPData, float3 cameraPos,
               KDNode* kdNodes, int numKDNodes, int* triangleIndices,
               int numTriangleIndices, float3 sceneMin, float3 sceneMax,
               int* statsBuffer) {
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

	float3 color = make_float3(0.0f, 0.0f, 0.0f);
	float3 currentOrigin = cameraPos;
	float3 currentDirection = dir;
	float3 throughput = make_float3(1.0f, 1.0f, 1.0f);

	int steps = 0;
	for (int bounce = 0; bounce < kConfig.bounces; bounce++) {
		float closestHit = 1e20f;
		int hitMaterialIdx = -1;
		float3 hitPoint;
		float3 normal;

		if constexpr (Strat == KDStrategy::Stack) {
			stackTraverse(currentOrigin, currentDirection, kdNodes, triangles,
			              triangleIndices, closestHit, hitMaterialIdx, normal,
			              sceneMin, sceneMax, steps);
		} else if constexpr (Strat == KDStrategy::Restart) {
			restartTraverse(currentOrigin, currentDirection, kdNodes, triangles,
			                triangleIndices, closestHit, hitMaterialIdx, normal,
			                sceneMin, sceneMax, steps);
		} else if constexpr (Strat == KDStrategy::ShortStack) {
			shortStackTraverse(currentOrigin, currentDirection, kdNodes,
			                   triangles, triangleIndices, closestHit,
			                   hitMaterialIdx, normal, sceneMin, sceneMax,
			                   steps);
		} else if constexpr (Strat == KDStrategy::None) {
			// simple loop, replaced by kd-tree
			for (int i = 0; i < numTriangles; ++i) {
				float tHit;
				int materialIdx;
				intersectTriangle(&triangles[i], currentDirection,
				                  currentOrigin, &tHit, &materialIdx);
				if (tHit > EPSILON && tHit < closestHit) {
					closestHit = tHit;
					hitMaterialIdx = materialIdx;
					normal = triangles[i].normal;
				}
			}
		}

		for (int i = 0; i < numSpheres; ++i) {
			float tHit;
			int materialIdx;
			intersectSphere(&spheres[i], currentDirection, currentOrigin, &tHit,
			                &materialIdx);
			if (tHit > EPSILON && tHit < closestHit) {
				closestHit = tHit;
				hitMaterialIdx = materialIdx;
				hitPoint = currentOrigin + currentDirection * tHit;
				normal = normalize(hitPoint - spheres[i].center);
			}
		}

		if (hitMaterialIdx >= 0) {
			hitPoint = currentOrigin + currentDirection * closestHit;

			MaterialGPU mat = materials[hitMaterialIdx];
			float r = 0.0f, g = 0.0f, b = 0.0f;

			phongGPU<Strat>(hitPoint, normal, &mat, currentOrigin, pointLights,
			                numPointLights, triangles, numTriangles, spheres,
			                numSpheres, kdNodes, triangleIndices, sceneMin,
			                sceneMax, &r, &g, &b, steps);

			color.x += r * throughput.x;
			color.y += g * throughput.y;
			color.z += b * throughput.z;

			bool pathFound = false;

			if (mat.T > 0.0f) {
				float3 n = normalize(normal);
				float3 incoming = currentDirection;

				float dotProd = dot(incoming, n);

				float cos, eta;
				if (dotProd < 0) {
					// entering
					cos = -dotProd;
					eta = 1.0f / mat.ior;

				} else {
					// leaving
					cos = dotProd;
					eta = mat.ior;
					n = n * -1.0f;
				}

				float k = 1.0f - eta * eta * (1.0f - cos * cos);

				if (k >= 0) {
					float3 result =
					    (incoming * eta + n * (eta * cos - sqrtf(k)));

					float3 refractedDir = normalize(result);
					currentOrigin = hitPoint + refractedDir * EPSILON;
					currentDirection = refractedDir;

					throughput.x *= mat.T;
					throughput.y *= mat.T;
					throughput.z *= mat.T;

					pathFound = true;
				} else {
					float3 reflectedVec = reflect(incoming, n);
					currentOrigin = hitPoint + reflectedVec * EPSILON;
					currentDirection = reflectedVec;
					pathFound = true;
				}
			}

			if (!pathFound && mat.ks > 0.0f) {
				float3 incoming = normalize(currentOrigin - hitPoint);
				float3 reflectedVec = reflect(incoming, normal);

				currentOrigin = hitPoint + reflectedVec * EPSILON;
				currentDirection = reflectedVec;

				throughput.x *= mat.ks;
				throughput.y *= mat.ks;
				throughput.z *= mat.ks;

				pathFound = true;
			}

			if (!pathFound) {
				break;
			}

		} else {
			color.x += clearColor.x * throughput.x;
			color.y += clearColor.y * throughput.y;
			color.z += clearColor.z * throughput.z;
			break;
		}
	}

	int pixelIndex = (y * width + x) * 3;

	if (kConfig.outputMode == HEATMAP) {
		float3 heat = stepsToHeatmap(steps);
		colorBuffer[pixelIndex + 0] = heat.x;
		colorBuffer[pixelIndex + 1] = heat.y;
		colorBuffer[pixelIndex + 2] = heat.z;
	} else {
		colorBuffer[pixelIndex + 0] = color.x;
		colorBuffer[pixelIndex + 1] = color.y;
		colorBuffer[pixelIndex + 2] = color.z;
	}

	if (kConfig.collectStatistics == 1 && statsBuffer != nullptr) {
		statsBuffer[y * width + x] = steps;
	}
}

void cudaRayTracing(const std::vector<std::unique_ptr<Object>>& objects,
                    const std::vector<Material>& materials,
                    const std::vector<PointLight>& lights, SGLContext& ctx,
                    float* colorBuffer, int width, int height,
                    Matrix& inverseMVP, Vector& cameraPos, KDStrategy KDstrat) {
	clearColorGPU =
	    make_float3(ctx.clearColor[0], ctx.clearColor[1], ctx.clearColor[2]);
	// prepare data to be GPU-friendly

	// materials from std::vector to array of MaterialGPU
	int numMaterials = materials.size();
	std::vector<MaterialGPU> gpuMaterials;
	for (size_t i = 0; i < materials.size(); ++i) {
		gpuMaterials.push_back(createMaterialGPU(materials[i]));
	}

	// triangles from std::vector to array of TriangleGPU
	int numTriangles = 0;
	int numSpheres = 0;
	std::vector<TriangleGPU> gpuTris;
	std::vector<SphereGPU> gpuSpheres;
	for (size_t i = 0; i < objects.size(); ++i) {
		Triangle* tri = dynamic_cast<Triangle*>(objects[i].get());
		Sphere* sph = dynamic_cast<Sphere*>(objects[i].get());

		if (tri) {
			gpuTris.push_back(createTriangleGPU(
			    tri->v0, tri->v1, tri->v2, tri->getMaterial()->identifier));
			numTriangles++;

		} else if (sph) {
			gpuSpheres.push_back(createSphereGPU(
			    sph->center, sph->radius, sph->getMaterial()->identifier));
			numSpheres++;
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

	// construct kd-tree
	AABB sceneAABB;
	buildKDTree(gpuTris.data(), numTriangles, kdNodes, numNodes,
	            triangleIndices, numTriangleIndices, sceneAABB);

	// print some stats about the tree
	std::cout << "KD-Tree constructed with " << numNodes << " nodes and "
	          << numTriangleIndices << " triangle indices." << std::endl;

	launchKernels(colorBuffer, width, height, gpuTris.data(), numTriangles,
	              gpuSpheres.data(), numSpheres, gpuMaterials.data(),
	              numMaterials, gpuPointLights.data(), numPointLights,
	              inverseMVPData, cameraPosGPU, sceneAABB, KDstrat);
}

void launchKernels(float* colorBuffer, int width, int height,
                   TriangleGPU* triangles, int numTriangles, SphereGPU* spheres,
                   int numSpheres, MaterialGPU* materials, int numMaterials,
                   PointLightGPU* pointLights, int numPointLights,
                   float* inverseMVPData, float3 cameraPos, AABB sceneAABB,
                   KDStrategy KDstrat) {
	// cudaMalloc the necessary data and cudaMemcpy to device
	TriangleGPU* d_triangles;
	size_t triSize = numTriangles * sizeof(TriangleGPU);
	cudaMalloc(&d_triangles, triSize);
	cudaMemcpy(d_triangles, triangles, triSize, cudaMemcpyHostToDevice);

	SphereGPU* d_spheres;
	size_t sphSize = numSpheres * sizeof(SphereGPU);
	cudaMalloc(&d_spheres, sphSize);
	cudaMemcpy(d_spheres, spheres, sphSize, cudaMemcpyHostToDevice);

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

	// kd-tree
	KDNode* d_kd_nodes;
	size_t kdNodesSize = numNodes * sizeof(KDNode);
	cudaMalloc(&d_kd_nodes, kdNodesSize);
	cudaMemcpy(d_kd_nodes, kdNodes.data(), kdNodesSize, cudaMemcpyHostToDevice);
	int* d_triangle_indices;
	size_t triIndicesSize = numTriangleIndices * sizeof(int);
	cudaMalloc(&d_triangle_indices, triIndicesSize);
	cudaMemcpy(d_triangle_indices, triangleIndices.data(), triIndicesSize,
	           cudaMemcpyHostToDevice);

	int* d_statsBuffer = nullptr;
	if (hostConfig.collectStatistics == 1) {
		cudaMalloc(&d_statsBuffer, width * height * sizeof(int));
		cudaMemset(d_statsBuffer, 0, width * height * sizeof(int));
	}

	// size is always 512x512
	dim3 blockSize(16, 16);
	dim3 gridSize((width + blockSize.x - 1) / blockSize.x,
	              (height + blockSize.y - 1) / blockSize.y);

	// warmup
	for (int i = 0; i < hostConfig.warmupFrames; i++) {
		switch (KDstrat) {
		case KDStrategy::None:
			raytraceKernel<KDStrategy::None><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::Stack:
			raytraceKernel<KDStrategy::Stack><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::Restart:
			raytraceKernel<KDStrategy::Restart><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::ShortStack:
			raytraceKernel<KDStrategy::ShortStack><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		}
	}
	cudaDeviceSynchronize();

	// timing
	cudaEvent_t start, stop;
	cudaEventCreate(&start);
	cudaEventCreate(&stop);

	cudaEventRecord(start);

	// call the kernel
	for (int i = 0; i < hostConfig.iterations; i++) {
		switch (KDstrat) {
		case KDStrategy::None:
			raytraceKernel<KDStrategy::None><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::Stack:
			raytraceKernel<KDStrategy::Stack><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::Restart:
			raytraceKernel<KDStrategy::Restart><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		case KDStrategy::ShortStack:
			raytraceKernel<KDStrategy::ShortStack><<<gridSize, blockSize>>>(
			    d_ColorBuffer, width, height, d_triangles, numTriangles,
			    d_spheres, numSpheres, d_materials, numMaterials, d_pointLights,
			    numPointLights, clearColorGPU, d_inverseMVPData, cameraPos,
			    d_kd_nodes, numNodes, d_triangle_indices, numTriangleIndices,
			    sceneAABB.min, sceneAABB.max, d_statsBuffer);
			break;
		}
	}

	cudaEventRecord(stop);

	cudaEventSynchronize(stop);

	float totalMilliseconds = 0;
	cudaEventElapsedTime(&totalMilliseconds, start, stop);
	float avgMilliseconds = totalMilliseconds / (float)hostConfig.iterations;

	double seconds = avgMilliseconds / 1000.0;
	double mrays = ((double)width * (double)height) / (seconds * 1000000.0);

	printf("GPU Avg Time: %.4f ms | Perf: %.2f MRays/s\n", avgMilliseconds,
	       mrays);

	std::string stratName = "Unknown";
	if (KDstrat == KDStrategy::Stack)
		stratName = "stack";
	else if (KDstrat == KDStrategy::Restart)
		stratName = "restart";
	else if (KDstrat == KDStrategy::ShortStack)
		stratName = "short-stack";

	std::cout << "BENCHMARK_DATA," << stratName << "," << width << "," << height
	          << "," << avgMilliseconds << "," << mrays << std::endl;

	// copy results back
	cudaMemcpy(colorBuffer, d_ColorBuffer, colorBufferSize,
	           cudaMemcpyDeviceToHost);

	if (hostConfig.collectStatistics == 1 && d_statsBuffer != nullptr) {
		std::vector<int> h_stats(width * height);
		cudaMemcpy(h_stats.data(), d_statsBuffer, width * height * sizeof(int),
		           cudaMemcpyDeviceToHost);

		long long totalSteps = 0;
		for (int s : h_stats)
			totalSteps += s;
		double avgSteps = (double)totalSteps / (double)(width * height);

		std::cout << "STATS_DATA," << stratName << "," << avgSteps << std::endl;
	}

	if (d_statsBuffer)
		cudaFree(d_statsBuffer);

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

TriangleGPU createTriangleGPU(Vector v0, Vector v1, Vector v2,
                              int materialIdx) {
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

SphereGPU createSphereGPU(Vector center, float radius, int materialIdx) {
	SphereGPU sph;
	sph.center = make_float3(center.x, center.y, center.z);
	sph.radius = radius;
	sph.materialIdx = materialIdx;
	return sph;
}

PointLightGPU createPointLightGPU(PointLight& light) {
	PointLightGPU lightGPU;
	lightGPU.position =
	    make_float3(light.position.x, light.position.y, light.position.z);
	lightGPU.intensity =
	    make_float3(light.intensity.x, light.intensity.y, light.intensity.z);
	return lightGPU;
}
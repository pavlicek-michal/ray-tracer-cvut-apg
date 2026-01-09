#include <cstdio>
#include <iostream>

#include "float3_helpers.hpp"
#include "kd_tree.h"
#include "sgl_cuda.h"

float3 clearColorGPU = make_float3(0.0f, 0.0f, 0.0f);

// kd tree data
std::vector<KDNode> kdNodes;
int numNodes = 0;
std::vector<int> triangleIndices;
int numTriangleIndices = 0;

// generated with Gemini
__device__ bool intersectAABB(float3 rayOrigin, float3 rayDir, float3 boxMin,
                              float3 boxMax, float& tMin, float& tMax) {
	float3 invDir =
	    make_float3(1.0f / rayDir.x, 1.0f / rayDir.y, 1.0f / rayDir.z);
	float3 t0 = make_float3((boxMin.x - rayOrigin.x) * invDir.x,
	                        (boxMin.y - rayOrigin.y) * invDir.y,
	                        (boxMin.z - rayOrigin.z) * invDir.z);
	float3 t1 = make_float3((boxMax.x - rayOrigin.x) * invDir.x,
	                        (boxMax.y - rayOrigin.y) * invDir.y,
	                        (boxMax.z - rayOrigin.z) * invDir.z);

	float3 tmin_v =
	    make_float3(fminf(t0.x, t1.x), fminf(t0.y, t1.y), fminf(t0.z, t1.z));
	float3 tmax_v =
	    make_float3(fmaxf(t0.x, t1.x), fmaxf(t0.y, t1.y), fmaxf(t0.z, t1.z));

	tMin = fmaxf(tmin_v.x, fmaxf(tmin_v.y, tmin_v.z));
	tMax = fminf(tmax_v.x, fminf(tmax_v.y, tmax_v.z));

	return tMax >= tMin && tMax > 0;
}

__device__ void intersectTriangle(TriangleGPU* tri, float3 direction,
                                  float3 origin, float* tHit,
                                  int* hitMaterialIdx) {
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

__device__ void intersectSphere(SphereGPU* sphere, float3 direction,
                                float3 origin, float* tHit,
                                int* hitMaterialIdx) {
	float3 L = origin - sphere->center;
	float a = dot(direction, direction);
	float b = 2 * dot(direction, L);
	float c = dot(L, L) - sphere->radius * sphere->radius;

	float Det = b * b - 4 * a * c;
	float sqrtDet = sqrtf(Det);

	float final_t = -1.0f;

	if (Det < 0) {
		*tHit = -1.0f;
		return;

	} else if (Det == 0) {
		float t = -b / (2 * a);
		if (t > 0) {
			final_t = t;

		} else {
			*tHit = -1.0f;
			return;
		}

	} else {
		float t1 = (-b + sqrtDet) / (2 * a);
		float t2 = (-b - sqrtDet) / (2 * a);

		// now we want to find the smallest t greater than 0
		if (t1 > 0 && t2 > 0) {
			final_t = fminf(t1, t2);

		} else if (t1 > 0) {
			final_t = t1;

		} else if (t2 > 0) {
			final_t = t2;

		} else {
			*tHit = -1.0f;
			return;
		}
	}

	*tHit = final_t;
	*hitMaterialIdx = sphere->materialIdx;
}

__device__ __host__ float get_component(float3 v, int axis) {
	if (axis == 0)
		return v.x;
	if (axis == 1)
		return v.y;
	return v.z;
}

__device__ void stackTraverse(float3 rayOrigin, float3 rayDir, KDNode* kdNodes,
                              TriangleGPU* triangles, int* triangleIndices,
                              float& outDistance, int& outMaterialIdx,
                              float3& outNormal, float3 sceneMin,
                              float3 sceneMax) {
	float tMin, tMax;
	if (!intersectAABB(rayOrigin, rayDir, sceneMin, sceneMax, tMin, tMax)) {
		outDistance = 1e20f;
		outMaterialIdx = -1;
		return;
	}

	tMin = fmaxf(tMin, 0.0f);

	KDStack stack[KD_STACK_SIZE];
	int stackPtr = 0;
	int currNodeIdx = 0;

	outMaterialIdx = -1;

	while (true) {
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
				if (t > 0.001f && t < outDistance) {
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
                                float3 sceneMin, float3 sceneMax) {
	const float EPSILON = 1e-2f;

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
			float tSplit = (currNode.split - get_component(rayOrigin, axis)) /
			               (rayDirAxis == 0 ? 1e20f : rayDirAxis);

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
                                   float3 sceneMin, float3 sceneMax) {
	const float EPSILON = 1e-2f;
	outDistance = 1e20f;
	outMaterialIdx = -1;

	float tEnter, tLeave;
	if (!intersectAABB(rayOrigin, rayDir, sceneMin, sceneMax, tEnter, tLeave)) {
		return;
	}

	float tMin = fmaxf(tEnter, 0.0f);
	float tMax = tLeave;

	StackEntry stack[KD_SHORT_STACK_SIZE];
	int stackPointer = 0;

	int currNodeIdx = 0;
	while (tMin < tLeave) {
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
				if (hit < closestHit && hit >= tMin - EPSILON &&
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
				StackEntry& se = stack[--stackPointer];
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
			float tSplit = (currNode.split - get_component(rayOrigin, axis)) /
			               (rayDirAxis == 0 ? 1e20f : rayDirAxis);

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

__device__ void phongGPU(float3 surfacePoint, float3 surfaceNormal,
                         MaterialGPU* material, float3 cameraPosition,
                         PointLightGPU* lights, int numLights,
                         TriangleGPU* triangles, int numTriangles,
                         SphereGPU* spheres, int numSpheres, float* r, float* g,
                         float* b) {
	float3 viewDirection = normalize(cameraPosition - surfacePoint);

	for (int i = 0; i < numLights; ++i) {
		PointLightGPU light = lights[i];

		// shadow rays: calculate if the light is visible from the surface point
		bool visible = true;
		float3 surfaceToLight = light.position - surfacePoint;
		float lightDistance = length(surfaceToLight);
		float3 lightDir = normalize(surfaceToLight);

		float3 origin = surfacePoint + lightDir * 0.001f;
		float3 direction = lightDir;
		for (int j = 0; j < numTriangles; ++j) {
			TriangleGPU* triangle = &triangles[j];

			float currentT;
			int currentMaterialIdx;
			intersectTriangle(triangle, direction, origin, &currentT,
			                  &currentMaterialIdx);

			if (currentT < 0)
				continue;

			if (currentT > E && currentT < (lightDistance - E)) {
				visible = false;
				break;
			}
		}
		if (!visible) {
			continue;
		}

		for (int j = 0; j < numSpheres; ++j) {
			SphereGPU* sphere = &spheres[j];

			float currentT;
			int currentMaterialIdx;
			intersectSphere(sphere, direction, origin, &currentT,
			                &currentMaterialIdx);

			if (currentT < 0)
				continue;

			if (currentT > E && currentT < (lightDistance - E)) {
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
		float specularFactor = std::pow(fmaxf(0.0f, rDotV), material->shine);
		*r += light.intensity.x * material->ks * specularFactor;
		*g += light.intensity.y * material->ks * specularFactor;
		*b += light.intensity.z * material->ks * specularFactor;
	}
}

__global__ void raytraceKernel(float* colorBuffer, int width, int height,
                               TriangleGPU* triangles, int numTriangles,
                               SphereGPU* spheres, int numSpheres,
                               MaterialGPU* materials, int numMaterials,
                               PointLightGPU* pointLights, int numPointLights,
                               float3 clearColor, float* inverseMVPData,
                               float3 cameraPos, KDNode* kdNodes,
                               int numKDNodes, int* triangleIndices,
                               int numTriangleIndices, float3 sceneMin,
                               float3 sceneMax, KDStrategy KDstrat) {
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

	for (int bounce = 0; bounce < 9; bounce++) {
		float closestHit = 1e20f;
		int hitMaterialIdx = -1;
		float3 hitPoint;
		float3 normal;

		if (KDstrat == KDStrategy::Stack) {
			stackTraverse(currentOrigin, currentDirection, kdNodes, triangles,
			              triangleIndices, closestHit, hitMaterialIdx, normal,
			              sceneMin, sceneMax);
		} else if (KDstrat == KDStrategy::Restart) {
			restartTraverse(currentOrigin, currentDirection, kdNodes, triangles,
			                triangleIndices, closestHit, hitMaterialIdx, normal,
			                sceneMin, sceneMax);
		} else if (KDstrat == KDStrategy::ShortStack) {
			shortStackTraverse(currentOrigin, currentDirection, kdNodes,
			                   triangles, triangleIndices, closestHit,
			                   hitMaterialIdx, normal, sceneMin, sceneMax);
		}

		else if (KDstrat == KDStrategy::None) {
			// simple loop, replaced by kd-tree
			for (int i = 0; i < numTriangles; ++i) {
				float tHit;
				int materialIdx;
				intersectTriangle(&triangles[i], currentDirection,
				                  currentOrigin, &tHit, &materialIdx);
				if (tHit > 0.001f && tHit < closestHit) {
					closestHit = tHit;
					hitMaterialIdx = materialIdx;
					hitPoint = currentOrigin + currentDirection * tHit;
					normal = triangles[i].normal;
				}
			}
		}

		for (int i = 0; i < numSpheres; ++i) {
			float tHit;
			int materialIdx;
			intersectSphere(&spheres[i], currentDirection, currentOrigin, &tHit,
			                &materialIdx);
			if (tHit > 0.001f && tHit < closestHit) {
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

			phongGPU(hitPoint, normal, &mat, currentOrigin, pointLights,
			         numPointLights, triangles, numTriangles, spheres,
			         numSpheres, &r, &g, &b);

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
					currentOrigin = hitPoint + refractedDir * E;
					currentDirection = refractedDir;

					throughput.x *= mat.T;
					throughput.y *= mat.T;
					throughput.z *= mat.T;

					pathFound = true;
				}
			}

			if (!pathFound && mat.ks > 0.0f) {
				float3 incoming = normalize(currentOrigin - hitPoint);
				float3 reflectedVec = reflect(incoming, normal);

				currentOrigin = hitPoint + reflectedVec * E;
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

	colorBuffer[pixelIndex + 0] = color.x;
	colorBuffer[pixelIndex + 1] = color.y;
	colorBuffer[pixelIndex + 2] = color.z;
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
			gpuTris.push_back(makeTriangleGPU(tri->v0, tri->v1, tri->v2,
			                                  tri->getMaterial()->identifier));
			numTriangles++;

		} else if (sph) {
			gpuSpheres.push_back(makeSphereGPU(sph->center, sph->radius,
			                                   sph->getMaterial()->identifier));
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

	// size is always 512x512
	dim3 blockSize(16, 16);
	dim3 gridSize((width + blockSize.x - 1) / blockSize.x,
	              (height + blockSize.y - 1) / blockSize.y);

	// call the kernel
	raytraceKernel<<<gridSize, blockSize>>>(
	    d_ColorBuffer, width, height, d_triangles, numTriangles, d_spheres,
	    numSpheres, d_materials, numMaterials, d_pointLights, numPointLights,
	    clearColorGPU, d_inverseMVPData, cameraPos, d_kd_nodes, numNodes,
	    d_triangle_indices, numTriangleIndices, sceneAABB.min, sceneAABB.max,
	    KDstrat);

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

SphereGPU makeSphereGPU(Vector center, float radius, int materialIdx) {
	SphereGPU sph;
	sph.center = make_float3(center.x, center.y, center.z);
	sph.radius = radius;
	sph.materialIdx = materialIdx;
	return sph;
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
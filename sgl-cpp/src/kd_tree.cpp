/**
 * @file kd_tree.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include "kd_tree.h"
#include "config.h"

#include <algorithm>
#include <iostream>

void calculateStats(const KDNode& node, const std::vector<KDNode>& allNodes,
                    int currentDepth, KDStats& stats) {
	if (node.axis == 3) { // Leaf
		stats.leafNodes++;
		stats.maxDepth = std::max(stats.maxDepth, currentDepth);
		stats.totalTrianglesInLeaves += node.triangleCount;
	} else {
		stats.innerNodes++;
		if (node.leftChild != -1)
			calculateStats(allNodes[node.leftChild], allNodes, currentDepth + 1,
			               stats);
		if (node.rightChild != -1)
			calculateStats(allNodes[node.rightChild], allNodes,
			               currentDepth + 1, stats);
	}
}

AABB calculateAABB(const TriangleGPU* triangles,
                   const std::vector<int>& indices) {

	AABB bounds = {{std::numeric_limits<float>::max(),
	                std::numeric_limits<float>::max(),
	                std::numeric_limits<float>::max()},
	               {std::numeric_limits<float>::lowest(),
	                std::numeric_limits<float>::lowest(),
	                std::numeric_limits<float>::lowest()}};

	for (int idx : indices) {
		const TriangleGPU& tri = triangles[idx];
		bounds.min.x = std::min(
		    bounds.min.x, std::min(tri.v0.x, std::min(tri.v1.x, tri.v2.x)));
		bounds.min.y = std::min(
		    bounds.min.y, std::min(tri.v0.y, std::min(tri.v1.y, tri.v2.y)));
		bounds.min.z = std::min(
		    bounds.min.z, std::min(tri.v0.z, std::min(tri.v1.z, tri.v2.z)));
		bounds.max.x = std::max(
		    bounds.max.x, std::max(tri.v0.x, std::max(tri.v1.x, tri.v2.x)));
		bounds.max.y = std::max(
		    bounds.max.y, std::max(tri.v0.y, std::max(tri.v1.y, tri.v2.y)));
		bounds.max.z = std::max(
		    bounds.max.z, std::max(tri.v0.z, std::max(tri.v1.z, tri.v2.z)));
	}

	return bounds;
}

void buildKDTree(TriangleGPU* triangles, int numTriangles,
                 std::vector<KDNode>& outNodes, int& outNumNodes,
                 std::vector<int>& outTriangleIndices,
                 int& outNumTriangleIndices, AABB& outSceneAABB) {
	std::vector<int> allIndices;
	allIndices.reserve(numTriangles);
	for (int i = 0; i < numTriangles; i++) {
		allIndices.push_back(i);
	}

	// find AABB of all triangles
	AABB sceneAABB = calculateAABB(triangles, allIndices);
	outSceneAABB = sceneAABB;

	// create root node
	KDNode rootNode;
	rootNode.axis = 0;
	rootNode.leftChild = -1;
	rootNode.rightChild = -1;
	rootNode.triangleStart = 0;
	rootNode.triangleCount = numTriangles;

	outNodes.clear();
	outNodes.push_back(rootNode);

	splitKDNode(0, allIndices, sceneAABB, 0, triangles, outNodes,
	            outTriangleIndices);

	std::cout << "KD-Tree built." << std::endl;

	outNumNodes = outNodes.size();
	outNumTriangleIndices = outTriangleIndices.size();

	KDStats stats;
	if (!outNodes.empty()) {
		calculateStats(outNodes[0], outNodes, 0, stats);
	}
	stats.print();
}

float calculateSA(const AABB& aabb) {
	float dx = aabb.max.x - aabb.min.x;
	float dy = aabb.max.y - aabb.min.y;
	float dz = aabb.max.z - aabb.min.z;
	return 2.0f * (dx * dy + dy * dz + dz * dx);
}

float get_triangle_min(const TriangleGPU& triangle, int axis) {
	float v0 = get_component(triangle.v0, axis);
	float v1 = get_component(triangle.v1, axis);
	float v2 = get_component(triangle.v2, axis);
	return std::min({v0, v1, v2});
}

float get_triangle_max(const TriangleGPU& triangle, int axis) {
	float v0 = get_component(triangle.v0, axis);
	float v1 = get_component(triangle.v1, axis);
	float v2 = get_component(triangle.v2, axis);
	return std::max({v0, v1, v2});
}

void set_component(float3& set, int axis, float val) {
	if (axis == 0) {
		set.x = val;
	} else if (axis == 1) {
		set.y = val;
	} else if (axis == 2) {
		set.z = val;
	}
}

float3 vec_min(float3 a, float3 b) {
	return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}

float3 vec_max(float3 a, float3 b) {
	return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}

// Bin SAH optimization done by Gemini
struct Bin {
	AABB bounds;
	int count = 0;

	Bin() {
		// Initialize with invalid/inverted bounds so they grow correctly
		bounds.min = {1e30f, 1e30f, 1e30f};
		bounds.max = {-1e30f, -1e30f, -1e30f};
	}

	void grow(const AABB& box) {
		bounds.min = vec_min(bounds.min, box.min); // component-wise min
		bounds.max = vec_max(bounds.max, box.max); // component-wise max
	}
};

float3 get_triangle_aabb_min(const TriangleGPU& tri) {
	return {get_triangle_min(tri, 0), get_triangle_min(tri, 1),
	        get_triangle_min(tri, 2)};
}

float3 get_triangle_aabb_max(const TriangleGPU& tri) {
	return {get_triangle_max(tri, 0), get_triangle_max(tri, 1),
	        get_triangle_max(tri, 2)};
}

void splitKDNode(int nodeID, const std::vector<int>& indices, AABB currentAABB,
                 int depth, TriangleGPU* triangles,
                 std::vector<KDNode>& outNodes,
                 std::vector<int>& outTriangleIndices) {
	if (indices.size() <= 4 || depth >= hostConfig.kdMaxDepth) {
		KDNode& leafNode = outNodes[nodeID];
		leafNode.axis = 3;
		leafNode.triangleStart = outTriangleIndices.size();
		leafNode.triangleCount = indices.size();
		for (int idx : indices)
			outTriangleIndices.push_back(idx);
		return;
	}

	const int BINS = 32;
	float parentSA = calculateSA(currentAABB);
	float leafCost = (float)indices.size() * hostConfig.sahIntersectionCost;

	// SAH
	int bestAxis = -1;
	float bestSplitPos = -1.0f;
	float bestCost = std::numeric_limits<float>::max();

	AABB tightBounds = calculateAABB(triangles, indices);
	tightBounds.min = vec_max(tightBounds.min, currentAABB.min);
	tightBounds.max = vec_min(tightBounds.max, currentAABB.max);

	for (int axis = 0; axis < 3; axis++) {
		float minVal = get_component(tightBounds.min, axis);
		float maxVal = get_component(tightBounds.max, axis);
		float extent = maxVal - minVal;

		if (extent < 1e-5f)
			continue; // Axis too small to split

		Bin bins[BINS];

		// 3. Batch triangles into bins (O(N))
		for (int idx : indices) {
			// Calculate triangle centroid for binning
			float center = (get_triangle_min(triangles[idx], axis) +
			                get_triangle_max(triangles[idx], axis)) *
			               0.5f;

			// Map centroid to bin index [0, BINS-1]
			float binPos = (center - minVal) / extent;
			int binIdx = std::min(BINS - 1, std::max(0, (int)(binPos * BINS)));

			bins[binIdx].count++;

			// Reconstruct triangle AABB to grow the bin
			AABB triBox;
			// (Assuming you have a helper to get full AABB of a triangle)
			triBox.min = get_triangle_aabb_min(triangles[idx]);
			triBox.max = get_triangle_aabb_max(triangles[idx]);
			bins[binIdx].grow(triBox);
		}

		// 4. Evaluate split planes between bins (O(BINS))
		// Plane i splits bins [0..i] (left) and [i+1..N] (right)

		// Precompute Left Areas and Counts
		AABB leftArea[BINS - 1];
		int leftCount[BINS - 1];
		AABB accumBox;
		accumBox.min = {1e30f, 1e30f, 1e30f};
		accumBox.max = {-1e30f, -1e30f, -1e30f};
		int accumCount = 0;

		for (int i = 0; i < BINS - 1; i++) {
			accumCount += bins[i].count;

			if (bins[i].count > 0) {
				accumBox.min = vec_min(accumBox.min, bins[i].bounds.min);
				accumBox.max = vec_max(accumBox.max, bins[i].bounds.max);
			}

			leftCount[i] = accumCount;
			leftArea[i] = accumBox;
		}

		// Sweep Right and Calculate Cost
		accumBox.min = {1e30f, 1e30f, 1e30f};
		accumBox.max = {-1e30f, -1e30f, -1e30f};
		accumCount = 0;

		for (int i = BINS - 2; i >= 0; i--) {
			accumCount += bins[i + 1].count;

			if (bins[i + 1].count > 0) {
				accumBox.min = vec_min(accumBox.min, bins[i + 1].bounds.min);
				accumBox.max = vec_max(accumBox.max, bins[i + 1].bounds.max);
			}

			float pLeft = (parentSA > 0.001f)
			                  ? calculateSA(leftArea[i]) / parentSA
			                  : 0.0f;
			float pRight =
			    (parentSA > 0.001f) ? calculateSA(accumBox) / parentSA : 0.0f;

			// Simple SAH Cost
			float cost =
			    hostConfig.sahTraversalCost +
			    (pLeft * leftCount[i] * hostConfig.sahIntersectionCost) +
			    (pRight * accumCount * hostConfig.sahIntersectionCost);

			if (cost < bestCost) {
				bestCost = cost;
				bestAxis = axis;
				// Split position is the boundary between bin i and i+1
				bestSplitPos = minVal + (extent * ((float)(i + 1) / BINS));
			}
		}
	}

	// create indices
	std::vector<int> leftIndices, rightIndices;
	leftIndices.reserve(indices.size());
	rightIndices.reserve(indices.size());
	if (bestAxis != -1) {
		for (int idx : indices) {
			if (get_triangle_min(triangles[idx], bestAxis) < bestSplitPos)
				leftIndices.push_back(idx);
			if (get_triangle_max(triangles[idx], bestAxis) >= bestSplitPos)
				rightIndices.push_back(idx);
		}
	}

	float duplication = (float)(leftIndices.size() + rightIndices.size()) /
	                    (float)indices.size();

	float maxDup = (depth < 4) ? 1.50f : 1.15f;

	bool shouldStop =
	    (bestAxis == -1) || (bestCost >= leafCost) || (duplication > maxDup);

	if (shouldStop) {
		KDNode& leafNode = outNodes[nodeID];
		leafNode.axis = 3;
		leafNode.triangleStart = outTriangleIndices.size();
		leafNode.triangleCount = indices.size();
		for (int idx : indices)
			outTriangleIndices.push_back(idx);
		return;
	}

	AABB leftAABB = currentAABB;
	AABB rightAABB = currentAABB;

	set_component(leftAABB.max, bestAxis, bestSplitPos);
	set_component(rightAABB.min, bestAxis, bestSplitPos);

	// create child nodes
	KDNode leftNode;
	KDNode rightNode;
	leftNode.axis = 0;
	rightNode.axis = 0;
	leftNode.leftChild = -1;
	leftNode.rightChild = -1;
	rightNode.leftChild = -1;
	rightNode.rightChild = -1;
	int leftIdx = outNodes.size();
	int rightIdx = outNodes.size() + 1;
	outNodes[nodeID].axis = bestAxis;
	outNodes[nodeID].split = bestSplitPos;
	outNodes[nodeID].leftChild = leftIdx;
	outNodes[nodeID].rightChild = rightIdx;
	outNodes.push_back(leftNode);
	outNodes.push_back(rightNode);

	splitKDNode(leftIdx, leftIndices, leftAABB, depth + 1, triangles, outNodes,
	            outTriangleIndices);
	splitKDNode(rightIdx, rightIndices, rightAABB, depth + 1, triangles,
	            outNodes, outTriangleIndices);
}

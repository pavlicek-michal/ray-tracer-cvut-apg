/**
 * @file kd_tree.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include "kd_tree.h"

#include <algorithm>
#include <iostream>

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

void splitKDNode(int nodeID, const std::vector<int>& indices, AABB currentAABB,
                 int depth, TriangleGPU* triangles,
                 std::vector<KDNode>& outNodes,
                 std::vector<int>& outTriangleIndices) {
	float parentSA = calculateSA(currentAABB);
	float leafCost = (float)indices.size() * 3.0f;

	// SAH
	int bestAxis = -1;
	float bestSplitPos = -1.0f;
	float bestCost = std::numeric_limits<float>::max();

	for (int axis = 0; axis < 3; axis++) {
		std::vector<float> candidates;
		for (int idx : indices) {
			candidates.push_back(get_triangle_min(triangles[idx], axis));
			candidates.push_back(get_triangle_max(triangles[idx], axis));
		}
		std::sort(candidates.begin(), candidates.end());

		for (float position : candidates) {
			if (position <= get_component(currentAABB.min, axis) ||
			    position >= get_component(currentAABB.max, axis))
				continue;

			int nLeft = 0, nRight = 0;
			AABB leftBox = currentAABB, rightBox = currentAABB;

			set_component(leftBox.max, axis, position);
			set_component(rightBox.min, axis, position);

			for (int idx : indices) {
				if (get_triangle_min(triangles[idx], axis) < position)
					nLeft++;
				if (get_triangle_max(triangles[idx], axis) > position)
					nRight++;
			}

			float pLeft = calculateSA(leftBox) / parentSA;
			float pRight = calculateSA(rightBox) / parentSA;
			float cost =
			    2.0f + (pLeft * nLeft * 3.0f) + (pRight * nRight * 3.0f);

			if (cost < bestCost) {
				bestAxis = axis;
				bestSplitPos = position;
				bestCost = cost;
			}
		}
	}

	if (bestCost >= leafCost || depth >= MAX_KD_DEPTH || bestAxis == -1) {
		KDNode& leafNode = outNodes[nodeID];
		leafNode.axis = 3;
		leafNode.triangleStart = outTriangleIndices.size();
		leafNode.triangleCount = indices.size();
		for (int idx : indices) {
			outTriangleIndices.push_back(idx);
		}
		return;
	}

	// create indices
	std::vector<int> leftIndices, rightIndices;
	for (int idx : indices) {
		if (get_triangle_min(triangles[idx], bestAxis) < bestSplitPos)
			leftIndices.push_back(idx);
		if (get_triangle_max(triangles[idx], bestAxis) >= bestSplitPos)
			rightIndices.push_back(idx);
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

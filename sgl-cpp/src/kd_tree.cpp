/**
 * @file kd_tree.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include "kd_tree.h"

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
	std::cout << "Building KD-Tree with " << numTriangles << " triangles..."
	          << std::endl;

	// temp full indices list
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

void splitKDNode(int nodeID, const std::vector<int>& indices, AABB currentAABB,
                 int depth, TriangleGPU* triangles,
                 std::vector<KDNode>& outNodes,
                 std::vector<int>& outTriangleIndices) {
	if (indices.size() <= MAX_TRIANGLES_PER_LEAF || depth >= MAX_KD_DEPTH) {
		KDNode& leafNode = outNodes[nodeID];
		leafNode.axis = 3;
		leafNode.triangleStart = outTriangleIndices.size();
		leafNode.triangleCount = indices.size();
		for (int idx : indices) {
			outTriangleIndices.push_back(idx);
		}
		return;
	}

	int axis = depth % 3;
	float median = 0.5f * (get_component(currentAABB.min, axis) +
	                       get_component(currentAABB.max, axis));

	// update new AABBs
	AABB leftAABB = currentAABB;
	AABB rightAABB = currentAABB;
	if (axis == 0) {
		leftAABB.max.x = median;
		rightAABB.min.x = median;
	} else if (axis == 1) {
		leftAABB.max.y = median;
		rightAABB.min.y = median;
	} else {
		leftAABB.max.z = median;
		rightAABB.min.z = median;
	}

	// create indices
	std::vector<int> leftIndices;
	std::vector<int> rightIndices;

	for (int idx : indices) {
		if (get_component(triangles[idx].v0, axis) <= median ||
		    get_component(triangles[idx].v1, axis) <= median ||
		    get_component(triangles[idx].v2, axis) <= median) {
			leftIndices.push_back(idx);
		}

		if (get_component(triangles[idx].v0, axis) >= median ||
		    get_component(triangles[idx].v1, axis) >= median ||
		    get_component(triangles[idx].v2, axis) >= median) {
			rightIndices.push_back(idx);
		}
	}

	if (leftIndices.size() == indices.size() ||
	    rightIndices.size() == indices.size()) {
		// cannot split further, make leaf
		KDNode& leafNode = outNodes[nodeID];
		leafNode.axis = 3;
		leafNode.triangleStart = outTriangleIndices.size();
		leafNode.triangleCount = indices.size();
		for (int idx : indices) {
			outTriangleIndices.push_back(idx);
		}
		return;
	}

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
	outNodes[nodeID].axis = axis;
	outNodes[nodeID].split = median;
	outNodes[nodeID].leftChild = leftIdx;
	outNodes[nodeID].rightChild = rightIdx;
	outNodes.push_back(leftNode);
	outNodes.push_back(rightNode);

	splitKDNode(leftIdx, leftIndices, leftAABB, depth + 1, triangles, outNodes,
	            outTriangleIndices);
	splitKDNode(rightIdx, rightIndices, rightAABB, depth + 1, triangles,
	            outNodes, outTriangleIndices);
}

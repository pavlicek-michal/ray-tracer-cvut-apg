#pragma once

#include <vector>

#include "cuda_helpers.h"

struct KDNode {
	float split; // The coordinate of the split plane
	short axis;  // 0:X, 1:Y, 2:Z, 3:Leaf

	union {
		int leftChild;     // Index of left child in the node array
		int triangleStart; // Index into the triangle index buffer (for leaves)
	};

	union {
		int rightChild;    // Index of right child in the node array
		int triangleCount; // Number of triangles in this leaf
	};
};

static const int MAX_TRIANGLES_PER_LEAF = 8;
static const int MAX_KD_DEPTH = 20;

void buildKDTree(TriangleGPU* triangles, int numTriangles,
                 std::vector<KDNode>& outNodes, int& outNumNodes,
                 std::vector<int>& outTriangleIndices,
                 int& outNumTriangleIndices, AABB& outSceneAABB);

void splitKDNode(int nodeID, const std::vector<int>& indices, AABB currentAABB,
                 int depth, TriangleGPU* triangles,
                 std::vector<KDNode>& outNodes,
                 std::vector<int>& outTriangleIndices);

AABB calculateAABB(const TriangleGPU* triangles,
                   const std::vector<int>& indices);
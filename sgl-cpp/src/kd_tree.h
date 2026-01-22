/**
 * @file kd_tree.h
 * @brief Header file for KD-tree construction and traversal.
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include <vector>

#include "cuda_helpers.h"

/**
 * @brief Structure representing a node in the KD-tree.
 */
struct KDNode {
	float split; ///< The coordinate of the split plane
	short axis;  ///< 0:X, 1:Y, 2:Z, 3:Leaf

	union {
		int leftChild;     ///< Index of left child in the node array
		int triangleStart; ///< Index into the triangle index buffer (for
		                   ///< leaves)
	};

	union {
		int rightChild;    ///< Index of right child in the node array
		int triangleCount; ///< Number of triangles in this leaf
	};
};

static const int MAX_TRIANGLES_PER_LEAF =
    8;                              ///< Maximum triangles per leaf node
static const int MAX_KD_DEPTH = 20; ///< Maximum depth of the KD-tree

/**
 * @brief Builds a KD-tree from the given triangles.
 * @param triangles Pointer to the triangle data.
 * @param numTriangles Number of triangles.
 * @param outNodes Output vector to store the KD-tree nodes.
 * @param outNumNodes Output parameter for the number of nodes.
 * @param outTriangleIndices Output vector to store triangle indices.
 * @param outNumTriangleIndices Output parameter for the number of triangle
 * indices.
 * @param outSceneAABB Output parameter for the scene's axis-aligned bounding
 * box.
 */
void buildKDTree(TriangleGPU* triangles, int numTriangles,
                 std::vector<KDNode>& outNodes, int& outNumNodes,
                 std::vector<int>& outTriangleIndices,
                 int& outNumTriangleIndices, AABB& outSceneAABB);

/**
 * @brief Recursively splits a KD-tree node.
 * @param nodeID ID of the current node.
 * @param indices Indices of triangles in the current node.
 * @param currentAABB Axis-aligned bounding box of the current node.
 * @param depth Current depth in the KD-tree.
 * @param triangles Pointer to the triangle data.
 * @param outNodes Output vector to store the KD-tree nodes.
 * @param outTriangleIndices Output vector to store triangle indices.
 */
void splitKDNode(int nodeID, const std::vector<int>& indices, AABB currentAABB,
                 int depth, TriangleGPU* triangles,
                 std::vector<KDNode>& outNodes,
                 std::vector<int>& outTriangleIndices);

/**
 * @brief Calculates the axis-aligned bounding box for a set of triangles.
 * @param triangles Pointer to the triangle data.
 * @param indices Indices of triangles to include in the AABB calculation.
 * @return The calculated axis-aligned bounding box.
 */
AABB calculateAABB(const TriangleGPU* triangles,
                   const std::vector<int>& indices);

// stats
struct KDStats {
	int innerNodes = 0;
	int leafNodes = 0;
	int maxDepth = 0;
	size_t totalTrianglesInLeaves = 0;

	void print() {
		printf("STATS_STRUCT,NI:%d,NL:%d,DMAX:%d,TriIndices:%llu\n", innerNodes,
		       leafNodes, maxDepth, totalTrianglesInLeaves);
	}
};
void calculateStats(const KDNode& node, const std::vector<KDNode>& allNodes,
                    int currentDepth, KDStats& stats);
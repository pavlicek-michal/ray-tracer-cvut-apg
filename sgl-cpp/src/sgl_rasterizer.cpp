
#include "sgl_rasterizer.h"
#include "sgl_draw.h"
#include "sgl_state.h"
#include <algorithm>
#include <iostream>

namespace SGLRasterizer {

void points(SGLContext& ctx, const std::vector<Vector>& vertices) {
	int size = std::max(1, (int)sgl_state.pointSize);
	int offset = size / 2;

	for (const auto& v : vertices) {
		int cx = (int)v.x;
		int cy = (int)v.y;
		for (int y = cy - offset; y <= cy + offset; ++y)
			for (int x = cx - offset; x <= cx + offset; ++x)
				putPixel(ctx, x, y);
	}
}

void lines(SGLContext& ctx, const std::vector<Vector>& vertices) {
	for (std::size_t i = 0; i + 1 < vertices.size(); i += 2)
		drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
		         (int)vertices[i + 1].x, (int)vertices[i + 1].y);
}

void lineStrip(SGLContext& ctx, const std::vector<Vector>& vertices) {
	for (std::size_t i = 0; i + 1 < vertices.size(); ++i)
		drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
		         (int)vertices[i + 1].x, (int)vertices[i + 1].y);
}

void lineLoop(SGLContext& ctx, const std::vector<Vector>& vertices) {
	for (std::size_t i = 0; i < vertices.size(); ++i)
		drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
		         (int)vertices[(i + 1) % vertices.size()].x,
		         (int)vertices[(i + 1) % vertices.size()].y);
}

// new
void circle(SGLContext& ctx, float x, float y, float z, float radius) {};

// new
void ellipse(SGLContext& ctx, float x, float y, float z, float a, float b) {};

// new
void arc(SGLContext& ctx, float x, float y, float z, float radius, float from,
         float to) {};

void triangles(SGLContext& ctx, const std::vector<Vector>& vertices) {
	// Process vertices in groups of 3
	for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
		const auto& v1 = vertices[i];
		const auto& v2 = vertices[i + 1];
		const auto& v3 = vertices[i + 2];

		switch (ctx.currentAreaMode) {
		case SGL_FILL:
			drawFilledTriangle(ctx, v1, v2, v3);
			break;
		case SGL_LINE:
			drawLine(ctx, v1.x, v1.y, v2.x, v2.y);
			drawLine(ctx, v2.x, v2.y, v3.x, v3.y);
			drawLine(ctx, v3.x, v3.y, v1.x, v1.y);
			break;
		case SGL_POINT:
			putPixel(ctx, v1.x, v1.y);
			putPixel(ctx, v2.x, v2.y);
			putPixel(ctx, v3.x, v3.y);
			break;
		}
	}
}

struct Edge {
	int yUpper, yLower;
	float xStep, xIntersection;

	Edge(float x1, float x2, float y1, float y2) {
		if (y1 < y2) {
			yUpper = (int)ceil(y2);
			// apply edge shortening
			yLower = (int)ceil(y1);
			xStep = (x2 - x1) / (y2 - y1); // inverse of slope
			xIntersection = x2;
		} else {
			yUpper = (int)ceil(y1);
			yLower = (int)ceil(y2);
			xStep = (x1 - x2) / (y1 - y2);
			xIntersection = x1;
		}
	}
};

struct AET // Active Edge Table
{
	std::vector<Edge> active_edges;

	// constructor
	AET() {}

	// update function for each scanline
	void update(std::vector<Edge>& globalEdges, int scanline) {
		removeIncactiveEdges(scanline);

		updateActiveEdges(globalEdges, scanline);
	}

	void removeIncactiveEdges(int scanline) {
		// remove edges where yLower == scanline
		active_edges.erase(std::remove_if(active_edges.begin(),
		                                  active_edges.end(),
		                                  [scanline](const Edge& e) {
			                                  return e.yLower == scanline;
		                                  }),
		                   active_edges.end());
	}

	void updateActiveEdges(const std::vector<Edge>& globalEdges, int scanline) {
		// add edges from global edge table where yUpper == scanline
		for (const auto& e : globalEdges) {
			if (e.yUpper == scanline) {
				active_edges.push_back(e);
			}
		}

		// sort edges by xIntersection
		std::sort(active_edges.begin(), active_edges.end(),
		          [](const Edge& a, const Edge& b) {
			          return a.xIntersection < b.xIntersection;
		          });
	}
};

void fill(SGLContext& ctx, const std::vector<Vector>& vertices) {
	// implementing the scanline algorithm from APG slides

	// find all edges
	std::vector<Edge> edges;
	int yMax = (int)ceil(vertices[0].y);
	int yMin = yMax;
	for (int i = 0; i < (int)vertices.size(); ++i) {
		int j = (i + 1) % vertices.size();

		// 1. remove all purely horizontal edges
		if (vertices[i].y == vertices[j].y)
			continue;

		// 2. Create Edge DS (Y_upper, Y_lower, X_step, X_intersection)
		Edge e =
		    Edge{vertices[i].x, vertices[j].x, vertices[i].y, vertices[j].y};
		edges.push_back(e);

		// 3. find global Ymax and Ymin
		if (e.yUpper > yMax) {
			yMax = e.yUpper;
		}
		if (e.yLower < yMin) {
			yMin = e.yLower;
		}
	}

	// sort by Y_upper from largest to smallest
	std::sort(edges.begin(), edges.end(),
	          [](const Edge& a, const Edge& b) { return a.yUpper > b.yUpper; });

	// ifwjiwf
	AET aet;
	for (int scanline = yMax; scanline > yMin; --scanline) {
		// updates the Active Edge Table for the current scanline
		// it is gonna hold only the relevant edges for the current scanline
		aet.update(edges, scanline);

		std::vector<Edge> curr_edges = aet.active_edges;

		// sort by xIntersection from smallest to largest
		std::sort(curr_edges.begin(), curr_edges.end(),
		          [](const Edge& a, const Edge& b) {
			          return a.xIntersection < b.xIntersection;
		          });

		if (curr_edges.size() % 2 != 0) {
			// something went wrong, edges should be in pairs
			std::cerr << "Error: odd number of edges at scanline " << scanline
			          << "\n";
			continue;
		}

		// for each pair of edges
		for (int i = 0; i <= curr_edges.size(); i += 2) {
			// fill the pixels in between them
			int xStart = (int)ceil(curr_edges[i].xIntersection);
			int xEnd = (int)floor(curr_edges[i + 1].xIntersection);

			for (int x = xStart; x < xEnd; ++x) {
				putPixel(ctx, x, scanline);
			}
		}

		// update xIntersection for each edge
		for (auto& e : aet.active_edges) {
			e.xIntersection -= e.xStep;
		}
	}
}

void polygon(SGLContext& ctx, const std::vector<Vector>& vertices) {
	// A polygon must have at least 3 vertices to be drawn.
	if (vertices.size() < 3) {
		return;
	}

	switch (ctx.currentAreaMode) {
	case SGL_FILL:
		fill(ctx, vertices);
		break;

	case SGL_LINE:
		lineLoop(ctx, vertices);
		break;

	case SGL_POINT:
		for (const auto& v : vertices) {
			putPixel(ctx, v.x, v.y);
		}
		break;
	}
}
} // namespace SGLRasterizer

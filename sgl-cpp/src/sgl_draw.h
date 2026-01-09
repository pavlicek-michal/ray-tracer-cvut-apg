/**
 * @file sgl_draw.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include "sgl_context.h"
#include "sgl_state.h"
#include <cmath>

/// Computes the index of the pixel in the color buffer
/**
    Computes the index of the pixel (x,y) in the color buffer of width 'width'.
    Each pixel has 3 floats (RGB).
*/
static inline int pixelIndex(int x, int y, int width) {
	return (y * width + x) * 3;
}

/// Puts pixel to the color buffer
/**
    Inserts the pixel to the coordinates (x,y) of the context color buffer.
    The pixel color is taken from the current context state (current color).
    The coordinates (0,0) correspond to the bottom-left corner of the buffer.
*/
static inline void putPixel(SGLContext& ctx, int x, int y) {
	if (x < 0 || x >= ctx.width || y < 0 || y >= ctx.height) {
		return;
	}
	int idx = pixelIndex(x, y, ctx.width);
	ctx.colorBuffer[idx] = sgl_state.currentColor[0];
	ctx.colorBuffer[idx + 1] = sgl_state.currentColor[1];
	ctx.colorBuffer[idx + 2] = sgl_state.currentColor[2];
}

static inline void putPixelUnsafe(SGLContext& ctx, const int x,
                                  const int y) noexcept {
	int idx = (y * ctx.width + x) * 3;
	float* buf = ctx.colorBuffer.data() + idx;
	buf[0] = sgl_state.currentColor[0];
	buf[1] = sgl_state.currentColor[1];
	buf[2] = sgl_state.currentColor[2];
}

static inline void putPixelWithDepth(SGLContext& ctx, const int x, const int y,
                                     const float z) noexcept {

	int idx = y * ctx.width + x;
	if (idx < 0 || idx > ctx.width * ctx.height * 3 - 3)
		return;
	if (ctx.depthTest && z < ctx.depthBuffer[idx] ) {
		int colorIndex = idx * 3;
		ctx.colorBuffer[colorIndex] = sgl_state.currentColor[0];
		ctx.colorBuffer[colorIndex + 1] = sgl_state.currentColor[1];
		ctx.colorBuffer[colorIndex + 2] = sgl_state.currentColor[2];

		ctx.depthBuffer[idx] = z;
	}
}

/// Draws a line using Bresenham's algorithm
/**
    Draws a line from (x0,y0) to (x1,y1) using Bresenham's algorithm.
    The pixel color is taken from the current context state (current color).
    The coordinates (0,0) correspond to the bottom-left corner of the buffer.
*/
static inline void drawLine(SGLContext& ctx, int x0, int y0, int x1, int y1) {
	// if we are sure we are in viewport, we can use putPixelUnsafe for speed
	// else we have to use putPixel which checks bounds
	void (*putPixelFunc)(SGLContext&, int, int) = &::putPixelUnsafe;

	// check if both points are not inside (if they are, we can hapily draw!)
	if (!((x0 >= 0 && x0 < ctx.width && y0 >= 0 && y0 < ctx.height) &&
	      (x1 >= 0 && x1 < ctx.width && y1 >= 0 && y1 < ctx.height))) {
		// check if both point are off the screen at the same side
		if ((x0 < 0 && x1 < 0) || (x0 >= ctx.width && x1 >= ctx.width) ||
		    (y0 < 0 && y1 < 0) || (y0 >= ctx.height && y1 >= ctx.height)) {
			return;
		}

		// else, we just accept that we have to check the pixel bounds and use
		// putPixel
		putPixelFunc = &::putPixel;
	}

	int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
	int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
	int err = dx + dy, e2;

	while (true) {
		putPixelFunc(ctx, x0, y0);
		if (x0 == x1 && y0 == y1)
			break;
		e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}

// used for filling a circle, where a simple vertical line is all thats needed
static inline void drawVerticalLine(SGLContext& ctx, int x0, int x1, int y) {
	if (y < 0 || y >= ctx.height)
		return;

	if (x0 > x1)
		std::swap(x0, x1);

	for (int x = std::max(x0, 0); x < std::min(x1, ctx.width); x++) {
		// we checked that we are within the bounds, can use unsafe
		putPixelUnsafe(ctx, x, y);
	}
}

/// @brief Draws a circle using Bresenham's circle algorithm
/// @param sx center x
/// @param sy center y
/// @param radius circle radius
static inline void circleBresenham(SGLContext& ctx, int sx, int sy,
                                   int radius) {
	// implementing the bresenham algo from APG lectures
	int y = radius;
	int x = 0;
	int p = 3 - 2 * radius;
	int fourX = 0;
	int fourY = 4 * radius;

	while (x <= y) {
		// using 8-way symmetry
		switch (ctx.currentAreaMode) {
		case SGL_FILL:
			// finds the points on y line and draws a straight line between them
			drawVerticalLine(ctx, sx - x, sx + x, sy + y);
			drawVerticalLine(ctx, sx - x, sx + x, sy - y);
			drawVerticalLine(ctx, sx - y, sx + y, sy + x);
			drawVerticalLine(ctx, sx - y, sx + y, sy - x);
			break;
		case SGL_LINE:
			putPixel(ctx, sx + x, sy + y);
			putPixel(ctx, sx + x, sy - y);
			putPixel(ctx, sx - x, sy + y);
			putPixel(ctx, sx - x, sy - y);
			putPixel(ctx, sx + y, sy + x);
			putPixel(ctx, sx + y, sy - x);
			putPixel(ctx, sx - y, sy + x);
			putPixel(ctx, sx - y, sy - x);
		case SGL_POINT:
			putPixel(ctx, sx, sy);
			break;

		default:
			break;
		}

		if (p > 0) {
			y = y - 1;
			p = p - fourY + 4;
			fourY = fourY - 4;
		}
		p = p + fourX + 6;
		fourX = fourX + 4;
		x = x + 1;
	}
}

// new
static inline void drawFilledCircle(SGLContext& ctx /*idk*/) {

	// implementation
};
// new
static inline void drawFilledEllipse(SGLContext& ctx /*idk*/) {

	// implementation
};

// new
static inline void drawFilledTriangle(SGLContext& ctx, Vector v1, Vector v2,
                                      Vector v3) {

	// implementation
};

// new
static inline void drawFilledPolygon(SGLContext& ctx,
                                     std::vector<Vector>& vertices) {

	// implementation idk
};

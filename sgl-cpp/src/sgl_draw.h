#pragma once
#include "sgl_context.h"

/// Puts pixel to the color buffer
/**
    Inserts the pixel to the coordinates (x,y) of the context color buffer.
    The pixel color is taken from the current context state (current color).
    The coordinates (0,0) correspond to the bottom-left corner of the buffer.
*/
void putPixel(SGLContext &ctx, int x, int y);

/// Draws a line using Bresenham's algorithm
/**
    Draws a line from (x0,y0) to (x1,y1) using Bresenham's algorithm.
    The pixel color is taken from the current context state (current color).
    The coordinates (0,0) correspond to the bottom-left corner of the buffer.
*/
void drawLine(SGLContext &ctx, int x0, int y0, int x1, int y1);

/// Computes the index of the pixel in the color buffer
/**
    Computes the index of the pixel (x,y) in the color buffer of width 'width'.
    Each pixel has 3 floats (RGB).
*/
inline int pixelIndex(int x, int y, int width) { return (y * width + x) * 3; }


#pragma once
#include "sgl_context.h"

void putPixel(int x, int y, SGLContext &ctx);
void drawLine(int x0, int y0, int x1, int y1, SGLContext &ctx);

inline int pixelIndex(int x, int y, int width) { return (y * width + x) * 3; }


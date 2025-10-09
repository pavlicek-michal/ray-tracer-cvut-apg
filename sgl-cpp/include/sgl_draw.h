
#pragma once
#include "sgl_context.h"

void putPixel(SGLContext &ctx, int x, int y) ;
void drawLine(SGLContext &ctx, int x0, int y0, int x1, int y1 );

inline int pixelIndex(int x, int y, int width) { return (y * width + x) * 3; }


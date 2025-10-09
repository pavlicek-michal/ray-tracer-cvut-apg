#include "sgl_context.h"
#include "sgl_draw.h"
#include "sgl_state.h"


void putPixel(int x, int y, SGLContext &ctx) {
  if (x >= 0 && x < ctx.width && y >= 0 && y < ctx.height) {
    int idx = pixelIndex(x, y, ctx.width);
    ctx.colorBuffer[idx] = sgl_state.currentColor[0];
    ctx.colorBuffer[idx + 1] = sgl_state.currentColor[1];
    ctx.colorBuffer[idx + 2] = sgl_state.currentColor[2];
  }
}

void drawLine(int x0, int y0, int x1, int y1, SGLContext &ctx) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;

  while (true) {
    putPixel(x0, y0, ctx);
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





#pragma once
#include "sgl_context.h"

void putPixel(int x, int y, SGLContext &ctx);
void drawLine(int x0, int y0, int x1, int y1, SGLContext &ctx);


static void toNDC(Vector &v, SGLContext &ctx) {
  v[0] = ctx.vpX + (v[0] + 1.0f) * 0.5f * ctx.vpWidth;
  v[1] = ctx.vpY + (v[1] + 1.0f) * 0.5f * ctx.vpHeight;
}


static void applyMVPtoVertices(SGLContext &ctx, std::vector<Vector> &vertices) {
  Matrix mvpMatrix = ctx.projectionStack.back() * ctx.modelViewStack.back();

  // ModelView and Projection Transform
  for (auto &v : vertices) {
    v = mvpMatrix * v;

    if (v[3] > 0 && v[3] != 1) {
      v[0] /= v[3];
      v[1] /= v[3];
      v[2] /= v[3];
      v[3] = 1;
    }
    toNDC(v, ctx);
  }
}
static Vector applyMVPtoVertex(SGLContext &ctx, Vector v) {
  Matrix mvpMatrix = ctx.projectionStack.back() * ctx.modelViewStack.back();
  v = mvpMatrix * v;

  if (v[3] > 0 && v[3] != 1) {
    v[0] /= v[3];
    v[1] /= v[3];
    v[2] /= v[3];
    v[3] = 1;
  }

  toNDC(v, ctx);

  return v;
}




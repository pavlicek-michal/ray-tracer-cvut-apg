#include <sgl_math.h>
#include <sgl_context.h>
#include <sgl_transform.h>

void toNDC(SGLContext &ctx, Vector &v) {
  v[0] = ctx.vpX + (v[0] + 1.0f) * 0.5f * ctx.vpWidth;
  v[1] = ctx.vpY + (v[1] + 1.0f) * 0.5f * ctx.vpHeight;
}


void applyMVPtoVertices(SGLContext &ctx, std::vector<Vector> &vertices) {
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
    toNDC(ctx, v);
  }
}
Vector applyMVPtoVertex(SGLContext &ctx, Vector v) {
  Matrix mvpMatrix = ctx.projectionStack.back() * ctx.modelViewStack.back();
  v = mvpMatrix * v;

  if (v[3] > 0 && v[3] != 1) {
    v[0] /= v[3];
    v[1] /= v[3];
    v[2] /= v[3];
    v[3] = 1;
  }

  toNDC(ctx, v);

  return v;
}




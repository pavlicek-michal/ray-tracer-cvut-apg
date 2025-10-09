#include <sgl_context.h>
#include <sgl_math.h>
#include <sgl_transform.h>

void toNDC(const SGLContext &ctx, Vector &v) {
  v.x = ctx.vpX + (v.x + 1.0f) * 0.5f * ctx.vpWidth;
  v.y = ctx.vpY + (v.y + 1.0f) * 0.5f * ctx.vpHeight;
}

void orthoProjection(const SGLContext &ctx,
                     std::vector<Vector> &vertices,
                     const Matrix &mvpMatrix) {

  const float *a = mvpMatrix.getPointer();
  const float sx = ctx.vpX;
  const float sy = ctx.vpY;
  const float sw = ctx.vpWidth * 0.5f;
  const float sh = ctx.vpHeight * 0.5f;

  for (auto &v : vertices) {
    float x = v.x, y = v.y, z = v.z, w = v.w;

    v.x = a[0]  * x + a[4]  * y + a[8]  * z + a[12] * w;
    v.y = a[1]  * x + a[5]  * y + a[9]  * z + a[13] * w;
    v.z = a[2]  * x + a[6]  * y + a[10] * z + a[14] * w;
    v.w = a[3]  * x + a[7]  * y + a[11] * z + a[15] * w;

    v.x = sx + (v.x + 1.0f) * sw;
    v.y = sy + (v.y + 1.0f) * sh;
  }
}


void perspectiveProjection(const SGLContext &ctx,
                            std::vector<Vector> &vertices,
                            const Matrix &mvpMatrix) {

  const float *a = mvpMatrix.getPointer();
  const float sx = ctx.vpX;
  const float sy = ctx.vpY;
  const float sw = ctx.vpWidth * 0.5f;
  const float sh = ctx.vpHeight * 0.5f;

  for (auto &v : vertices) {
    float x = v.x, y = v.y, z = v.z, w = v.w;

    v.x = a[0]  * x + a[4]  * y + a[8]  * z + a[12] * w;
    v.y = a[1]  * x + a[5]  * y + a[9]  * z + a[13] * w;
    v.z = a[2]  * x + a[6]  * y + a[10] * z + a[14] * w;
    v.w = a[3]  * x + a[7]  * y + a[11] * z + a[15] * w;

    if (v.w > 0 && v.w != 1.0f) {
      float invW = 1.0f / v.w;
      v.x *= invW;
      v.y *= invW;
      v.z *= invW;
      v.w = 1.0f;
    }

    v.x = sx + (v.x + 1.0f) * sw;
    v.y = sy + (v.y + 1.0f) * sh;
  }
}


void applyMVPtoVertices(const SGLContext &ctx, std::vector<Vector> &vertices) {
  const Matrix &p = ctx.projectionStack.back();
  const Matrix &mv = ctx.modelViewStack.back();
  const Matrix mvpMatrix = p * mv;

  if (ctx.isOrtho)
    orthoProjection(ctx, vertices, mvpMatrix);
  else
    perspectiveProjection(ctx, vertices, mvpMatrix);
}

void applyMVPtoVertex(const SGLContext &ctx, Vector &v) {
  const Matrix &p = ctx.projectionStack.back();
  const Matrix &mv = ctx.modelViewStack.back();
  const Matrix mvpMatrix = p * mv;
  v = mvpMatrix * v;

  if (v.w > 0 && v.w != 1) {
    v.x /= v.w;
    v.y /= v.w;
    v.z /= v.w;
    v.w = 1;
  }

  toNDC(ctx, v);
}

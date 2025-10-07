//---------------------------------------------------------------------------
// sgl.cpp
// Empty implementation of the SGL (Simple Graphics Library)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------
#define _USE_MATH_DEFINES
#include "sgl.h"
#include "sgl_math.h"
#include <cmath>
#include <vector>

// struct Color
// {
//   float r, g, b;
// };
// static_assert(sizeof(Color) == 3 * sizeof(float), "Color must be tightly packed");

Vector operator*(const Matrix &m, const Vector &v)
{
  Vector result;

  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      result[i] += v[j] * m[j * 4 + i];
    }
  }

  return result;
}

Matrix operator*(const Matrix &m1, const Matrix &m2)
{
  Matrix result;

  for (int col = 0; col < 4; ++col)
  {
    for (int row = 0; row < 4; ++row)
    {
      float sum = 0;
      for (int k = 0; k < 4; ++k)
      {
        sum += m1[k * 4 + row] * m2[col * 4 + k];
      }
      result[col * 4 + row] = sum;
    }
  }
  return result;
}

inline int pixelIndex(int x, int y, int width)
{
  return (y * width + x) * 3;
}

struct SGLContext
{
  int width;
  int height;
  std::vector<float> colorBuffer; // RGB floats
  std::array<float, 12> clearColor;

  // Viewport state
  int vpX, vpY, vpWidth, vpHeight;

  // Matrix stacks
  std::vector<Matrix> modelViewStack;
  std::vector<Matrix> projectionStack;
  sglEMatrixMode currentMatrixMode;

  // flags
  bool depthTest;
};

static std::vector<SGLContext> _contexts; // list of all contexts
static int _currentContext = -1;

static struct
{
  sglEElementType type = SGL_POINTS; // current primitive type
  std::vector<Vector> vertices;      // collected vertices (x,y,z,w)
  std::array<float, 12> currentColor = {0, 0, 0};
  int pointSize = 1;
} drawingState;

Matrix identityMatrix()
{
  Matrix m;
  m.data = {
      1, 0, 0, 0,
      0, 1, 0, 0,
      0, 0, 1, 0,
      0, 0, 0, 1};
  return m;
}

void putPixel(int x, int y, SGLContext &ctx)
{
  if (x >= 0 && x < ctx.width && y >= 0 && y < ctx.height)
  {
    int idx = pixelIndex(x, y, ctx.width);
    ctx.colorBuffer[idx] = drawingState.currentColor[0];
    ctx.colorBuffer[idx + 1] = drawingState.currentColor[1];
    ctx.colorBuffer[idx + 2] = drawingState.currentColor[2];
  }
}

void drawLine(int x0, int y0, int x1, int y1, SGLContext &ctx)
{
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;

  while (true)
  {
    putPixel(x0, y0, ctx);
    if (x0 == x1 && y0 == y1)
      break;
    e2 = 2 * err;
    if (e2 >= dy)
    {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx)
    {
      err += dx;
      y0 += sy;
    }
  }
}

/// Current error code.
static sglEErrorCode _libStatus = SGL_NO_ERROR;

static inline void setErrCode(sglEErrorCode c)
{
  if (_libStatus == SGL_NO_ERROR)
    _libStatus = c;
}

//---------------------------------------------------------------------------
// sglGetError()
//---------------------------------------------------------------------------
sglEErrorCode sglGetError(void)
{
  sglEErrorCode ret = _libStatus;
  _libStatus = SGL_NO_ERROR;
  return ret;
}

//---------------------------------------------------------------------------
// sglGetErrorString()
//---------------------------------------------------------------------------
const char *sglGetErrorString(sglEErrorCode error)
{
  static const char *errStrigTable[] =
      {
          "Operation succeeded",
          "Invalid argument(s) to a call",
          "Invalid enumeration argument(s) to a call",
          "Invalid call",
          "Quota of internal resources exceeded",
          "Internal library error",
          "Matrix stack overflow",
          "Matrix stack underflow",
          "Insufficient memory to finish the requested operation"};

  if ((int)error < (int)SGL_NO_ERROR || (int)error > (int)SGL_OUT_OF_MEMORY)
    return "Invalid value passed to sglGetErrorString()";

  return errStrigTable[(int)error];
}

//---------------------------------------------------------------------------
// Initialization functions
//---------------------------------------------------------------------------

void sglInit(void)
{
  _libStatus = SGL_NO_ERROR;
  _contexts.clear();
  _currentContext = -1;
}

void sglFinish(void)
{
  _contexts.clear();
  _contexts.shrink_to_fit();
  _currentContext = -1;
}

int sglCreateContext(int width, int height)
{
  SGLContext ctx;
  ctx.width = width;
  ctx.height = height;
  ctx.colorBuffer.resize(width * height * 3);
  ctx.clearColor = {0, 0, 0};
  ctx.modelViewStack.push_back(identityMatrix());
  ctx.projectionStack.push_back(identityMatrix());

  _contexts.push_back(std::move(ctx));
  return (int)_contexts.size() - 1;
}

void sglDestroyContext(int id)
{
  if (id >= 0 && id < (int)_contexts.size())
  {
    // mark as destroyed (simple version)
    if (_currentContext == id)
      _currentContext = -1;
  }
}

void sglSetContext(int id)
{
  if (id >= 0 && id < (int)_contexts.size())
    _currentContext = id;
  else
    setErrCode(SGL_INVALID_VALUE);
}

int sglGetContext(void)
{
  return _currentContext;
}

float *sglGetColorBufferPointer()
{
  if (_currentContext < 0)
    return nullptr;
  return _contexts[_currentContext].colorBuffer.data();
}

//---------------------------------------------------------------------------
// Drawing functions
//---------------------------------------------------------------------------

void sglClearColor(float r, float g, float b, float a)
{
  if (_currentContext < 0)
    return;
  _contexts[_currentContext].clearColor = {r, g, b};
}

void sglClear(unsigned what)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];

  if (what & SGL_COLOR_BUFFER_BIT)
  {
    for (int i = 0; i < ctx.colorBuffer.size() / 3; i++)
    {
      ctx.colorBuffer[i * 3] = ctx.clearColor[0];
      ctx.colorBuffer[i * 3 + 1] = ctx.clearColor[1];
      ctx.colorBuffer[i * 3 + 2] = ctx.clearColor[2];
    }
  }
}

void sglBegin(sglEElementType mode)
{
  if (_currentContext < 0)
    return;
  drawingState.vertices.clear();
  // TODO: a simpler check
  switch (mode)
  {
  case SGL_LINES:
  case SGL_POINTS:
  case SGL_LINE_STRIP:
  case SGL_LINE_LOOP:
    drawingState.type = mode;
    break;
  default:
    setErrCode(SGL_INVALID_ENUM);
  }
}

void rasterize(SGLContext &ctx, std::vector<Vector> &vertices)
{
  if (drawingState.type == SGL_POINTS)
  {
    int size = drawingState.pointSize;
    if (size < 1)
      size = 1;

    int offset = size / 2;

    for (const auto &v : vertices)
    {
      int center_px = v.x;
      int center_py = v.y;

      for (int y = center_py - offset; y <= center_py + offset; ++y)
      {
        for (int x = center_px - offset; x <= center_px + offset; ++x)
        {
          putPixel(x, y, ctx);
        }
      }
    }
  }
  else if (drawingState.type == SGL_LINES)
  {
    for (size_t i = 0; i + 1 < vertices.size(); i += 2)
    {
      auto &v1 = vertices[i];
      auto &v2 = vertices[i + 1];
      drawLine((int)v1[0], (int)v1[1],
               (int)v2[0], (int)v2[1],
               ctx);
    }
  }
  else if (drawingState.type == SGL_LINE_STRIP)
  {
    for (size_t i = 0; i + 1 < vertices.size(); i++)
    {
      auto &v1 = vertices[i];
      auto &v2 = vertices[i + 1];
      drawLine((int)v1[0], (int)v1[1],
               (int)v2[0], (int)v2[1],
               ctx);
    }
  }
  else if (drawingState.type == SGL_LINE_LOOP)
  {
    for (size_t i = 0; i < vertices.size(); i++)
    {
      auto &v1 = vertices[i];
      auto &v2 = vertices[(i + 1) % vertices.size()];
      drawLine((int)v1[0], (int)v1[1],
               (int)v2[0], (int)v2[1],
               ctx);
    }
  }

}

std::vector<Vector> mvp(SGLContext &ctx)
{
  std::vector<Vector> transformed_vertices;

  Matrix final_transformation = ctx.projectionStack.back() * ctx.modelViewStack.back();

  for (auto vertex : drawingState.vertices)
  {
    Vector transformed_v = final_transformation * vertex;

    // NDC
    if (transformed_v[3] != 0)
    {
      transformed_v[0] /= transformed_v[3];
      transformed_v[1] /= transformed_v[3];
      transformed_v[2] /= transformed_v[3];
      transformed_v[3] = 1;
    }

    transformed_v[0] = ctx.vpX + (transformed_v[0] + 1.0f) * 0.5f * ctx.vpWidth;
    transformed_v[1] = ctx.vpY + (transformed_v[1] + 1.0f) * 0.5f * ctx.vpHeight;

    transformed_vertices.push_back(transformed_v);
  }

  return transformed_vertices;
}

static Vector applyMVPtoVertex(Vector v) {
    SGLContext& ctx = _contexts[_currentContext];
    Matrix mvpMatrix = ctx.projectionStack.back() * ctx.modelViewStack.back();
    v = mvpMatrix * v;

    if (v[3] != 0) {
        v[0] /= v[3];
        v[1] /= v[3];
        v[2] /= v[3];
    }

    v[0] = ctx.vpX + (v[0] + 1.0f) * 0.5f * ctx.vpWidth;
    v[1] = ctx.vpY + (v[1] + 1.0f) * 0.5f * ctx.vpHeight;

    return v;
}

// sglEnd should:
//  * apply MVP matrices to all vertices
//  * rasterize using transformed vertices
//  * clear the buffer
void sglEnd(void)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];

  auto transformed_vertices = mvp(ctx);

  rasterize(ctx, transformed_vertices);

  drawingState.vertices.clear();
}

void sglVertex4f(float x, float y, float z, float w) {}

void sglVertex3f(float x, float y, float z) {}

void sglVertex2f(float x, float y)
{
  drawingState.vertices.push_back({x, y, 0, 1});
}

void circle_bresenham(int sx, int sy, int radius)
{
  auto &ctx = _contexts[_currentContext];

  // implementing the bresenham algo from APG lectures
  int y = radius;
  int x = 0;
  int p = 3 - 2 * radius;
  int fourX = 0;
  int fourY = 4 * radius;

  while (x <= y)
  {
    putPixel(sx + x, sy + y, ctx);
    putPixel(sx + x, sy - y, ctx);
    putPixel(sx - x, sy + y, ctx);
    putPixel(sx - x, sy - y, ctx);
    putPixel(sx + y, sy + x, ctx);
    putPixel(sx + y, sy - x, ctx);
    putPixel(sx - y, sy + x, ctx);
    putPixel(sx - y, sy - x, ctx);

    if (p > 0)
    {
      y = y - 1;
      p = p - fourY + 4;
      fourY = fourY - 4;
    }
    p = p + fourX + 6;
    fourX = fourX + 4;
    x = x + 1;
  }
}

void sglCircle(float x, float y, float z, float radius)
{
  if (_currentContext < 0)
  {
    setErrCode(SGL_INVALID_OPERATION);
    return;
  }
  if (radius < 0.0f)
  {
    setErrCode(SGL_INVALID_VALUE);
    return;
  }

  auto &ctx = _contexts[_currentContext];

  // mvp transforming the center
  Vector center = {x, y, z, 1};

  auto modelview_m = ctx.modelViewStack.back();
  auto proj_m = ctx.projectionStack.back();

  auto mvp = proj_m * modelview_m;

  auto transformed_center = mvp * center;
  if (transformed_center.w != 0.0f)
  {
    transformed_center.x /= transformed_center.w;
    transformed_center.y /= transformed_center.w;
    transformed_center.z /= transformed_center.w;
    transformed_center.w = 1.0f;
  }

  float final_cx = ctx.vpX + (transformed_center[0] + 1.0f) * 0.5f * ctx.vpWidth;
  float final_cy = ctx.vpY + (transformed_center[1] + 1.0f) * 0.5f * ctx.vpHeight;

  // now we need to find the determinant of the whole pipeline matrix as described in sgl.h
  Matrix viewport_m = identityMatrix();
  viewport_m[0] = ctx.vpWidth / 2.0f;
  viewport_m[5] = ctx.vpHeight / 2.0f;

  Matrix final_m = viewport_m * mvp;

  float determinant = final_m[0] * final_m[5] - final_m[1] * final_m[4];
  float scale_factor = std::sqrt(fabs(determinant));
  float screen_radius = radius * scale_factor;
  circle_bresenham(final_cx, final_cy, screen_radius);
}

void sglEllipse(float x, float y, float z, float a, float b) {
    if (_currentContext < 0) { setErrCode(SGL_INVALID_OPERATION); return; }
    if (a <= 0.0f || b <= 0.0f) { setErrCode(SGL_INVALID_VALUE); return; }

    auto& ctx = _contexts[_currentContext];
    static constexpr int N = 40;
    float step = 2 * M_PI / N;

    Vector previous = { x + a * cos(0), y + b * sin(0),z,1};
    Vector mvp_current, mvp_previous = applyMVPtoVertex(previous);
    

    for (int i = 1; i <= N; ++i) {
        float theta = i * step;
        mvp_current = applyMVPtoVertex({ x + a * cos(theta ), y + b * sin(theta), z, 1 });
        drawLine(mvp_previous.x, mvp_previous.y, (int)mvp_current.x, (int)mvp_current.y, ctx);
        mvp_previous = mvp_current;
    }

}


void sglArc(float x, float y, float z, float radius, float from, float to) {
    if (_currentContext < 0) { setErrCode(SGL_INVALID_OPERATION); return; }
    if (radius <= 0.0f) { setErrCode(SGL_INVALID_VALUE); return; }

    auto& ctx = _contexts[_currentContext];
    int N = std::max(2, (int)(40 * fabs(to - from) / (2 * M_PI)));
    float step = (to - from) / (float)N;

    Vector previous = { x + radius * cos(from), y + radius * sin(from), z, 1 };
    Vector mvp_current, mvp_previous = applyMVPtoVertex(previous);

    for (int i = 1; i <= N; i++) {
        float theta = from + i * step;

        mvp_current = applyMVPtoVertex({ x + radius * cos(theta), y + radius * sin(theta), z, 1 });

        drawLine((int)mvp_previous.x, (int)mvp_previous.y,
            (int)mvp_current.x, (int)mvp_current.y, ctx);

        mvp_previous = mvp_current;
    }
}


//---------------------------------------------------------------------------
// Transform functions
//---------------------------------------------------------------------------

void sglMatrixMode(sglEMatrixMode mode)
{
  if (_currentContext < 0)
    return;
  if (mode == SGL_MODELVIEW || mode == SGL_PROJECTION)
    _contexts[_currentContext].currentMatrixMode = mode;
  else
    setErrCode(SGL_INVALID_ENUM);
}

void sglPushMatrix(void)
{
  auto &ctx = _contexts[_currentContext];
  if (ctx.currentMatrixMode == SGL_MODELVIEW)
  {
    auto top_matrix = ctx.modelViewStack.back();
    ctx.modelViewStack.push_back(top_matrix);
  }
  else
  {
    auto top_matrix = ctx.projectionStack.back();
    ctx.projectionStack.push_back(top_matrix);
  }
}

void sglPopMatrix(void)
{
  auto &ctx = _contexts[_currentContext];
  if (ctx.currentMatrixMode == SGL_MODELVIEW)
  {
    if (ctx.modelViewStack.size() > 1)
    {
      ctx.modelViewStack.pop_back();
    }
  }
  else
  {
    if (ctx.projectionStack.size() > 1)
    {
      ctx.projectionStack.pop_back();
    }
  }
}

void sglLoadIdentity(void)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  if (ctx.currentMatrixMode == SGL_MODELVIEW)
  {
    ctx.modelViewStack.push_back(identityMatrix());
  }
  else if (ctx.currentMatrixMode == SGL_PROJECTION)
  {
    ctx.projectionStack.push_back(identityMatrix());
  }
}

void sglLoadMatrix(const float *matrix) {}

void sglMultMatrix(const float *m)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  Matrix mat;
  std::copy(m, m + 16, mat.data.begin());

  if (ctx.currentMatrixMode == SGL_MODELVIEW)
    ctx.modelViewStack.back() = ctx.modelViewStack.back() * mat;
  else
    ctx.projectionStack.back() = ctx.projectionStack.back() * mat;
}

void sglTranslate(float x, float y, float z)
{
  Matrix transformation = identityMatrix();
  transformation[12] = x;
  transformation[13] = y;
  transformation[14] = z;
  sglMultMatrix(transformation.getPointer());
}

void sglScale(float scalex, float scaley, float scalez)
{
  Matrix scale = identityMatrix();
  scale[0] = scalex;
  scale[5] = scaley;
  scale[10] = scalez;
  sglMultMatrix(scale.getPointer());
}

void sglRotate2D(float angle, float centerx, float centery)
{
  sglTranslate(centerx, centery, 0);
  Matrix rotation = identityMatrix();
  rotation[0] = cos(angle);
  rotation[4] = -sin(angle);
  rotation[1] = sin(angle);
  rotation[5] = cos(angle);

  sglMultMatrix(rotation.getPointer());
  sglTranslate(-centerx, -centery, 0);
}

void sglRotateY(float angle) {}

void sglOrtho(float left, float right, float bottom, float top, float near, float far)
{
  /*
    ( 2/(r-l)     0        0       -(r+l)/(r-l) )
    ( 0        2/(t-b).    0       -(t+b)/(t-b) )
    ( 0           0     -2/(f-n)   -(f+n)/(f-n) )
    ( 0           0        0             1      )
  */
  Matrix ortho;
  ortho[0] = 2 / (right - left);
  ortho[5] = 2 / (top - bottom);
  ortho[10] = -2 / (far - near);
  ortho[15] = 1;

  ortho[12] = -(right + left) / (right - left);
  ortho[13] = -(top + bottom) / (top - bottom);
  ortho[14] = -(far + near) / (far - near);

  sglMultMatrix(ortho.getPointer());
}

void sglFrustum(float left, float right, float bottom, float top, float near, float far) {}

void sglViewport(int x, int y, int width, int height)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  ctx.vpX = x;
  ctx.vpY = y;
  ctx.vpWidth = width;
  ctx.vpHeight = height;
}

//---------------------------------------------------------------------------
// Attribute functions
//---------------------------------------------------------------------------

void sglColor3f(float r, float g, float b)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  drawingState.currentColor = {r, g, b};
}

void sglAreaMode(sglEAreaMode mode) {}

void sglPointSize(float size)
{
  if (_currentContext < 0)
    return;
  drawingState.pointSize = size;
}

void sglEnable(sglEEnableFlags cap)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  if (cap & SGL_DEPTH_TEST)
  {
    ctx.depthTest = true;
  }
}

void sglDisable(sglEEnableFlags cap)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];
  if (cap & SGL_DEPTH_TEST)
  {
    ctx.depthTest = false;
  }
}

//---------------------------------------------------------------------------
// RayTracing oriented functions
//---------------------------------------------------------------------------

void sglBeginScene() {}

void sglEndScene() {}

void sglSphere(const float x,
               const float y,
               const float z,
               const float radius)
{
}

void sglMaterial(const float r,
                 const float g,
                 const float b,
                 const float kd,
                 const float ks,
                 const float shine,
                 const float T,
                 const float ior)
{
}

void sglPointLight(const float x,
                   const float y,
                   const float z,
                   const float r,
                   const float g,
                   const float b)
{
}

void sglRayTraceScene() {}

void sglRasterizeScene() {}

void sglEnvironmentMap(const int width,
                       const int height,
                       float *texels)
{
}

void sglEmissiveMaterial(const float r,
                         const float g,
                         const float b,
                         const float c0,
                         const float c1,
                         const float c2)
{
}

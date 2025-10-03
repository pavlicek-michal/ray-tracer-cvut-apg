//---------------------------------------------------------------------------
// sgl.cpp
// Empty implementation of the SGL (Simple Graphics Library)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------

#include "sgl.h"
#include <iostream>
#include <vector>

// struct Color
// {
//   float r, g, b;
// };
// static_assert(sizeof(Color) == 3 * sizeof(float), "Color must be tightly packed");

inline int pixelIndex(int x, int y, int width)
{
  return (y * width + x) * 3;
}

static std::array<float, 16> multiply(const std::array<float, 16> &A,
                                      const std::array<float, 16> &B)
{
  std::array<float, 16> R{};
  for (int col = 0; col < 4; ++col)
  {
    for (int row = 0; row < 4; ++row)
    {
      float sum = 0;
      for (int k = 0; k < 4; ++k)
      {
        sum += A[k * 4 + row] * B[col * 4 + k];
      }
      R[col * 4 + row] = sum;
    }
  }
  return R;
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
  std::vector<std::array<float, 16>> modelViewStack;
  std::vector<std::array<float, 16>> projectionStack;
  sglEMatrixMode currentMatrixMode;

  // flags
  bool depthTest;
};

static std::vector<SGLContext> _contexts; // list of all contexts
static int _currentContext = -1;

static struct
{
  sglEElementType type = SGL_POINTS;          // current primitive type
  std::vector<std::array<float, 4>> vertices; // collected vertices (x,y,z,w)
  std::array<float, 12> currentColor = {0, 0, 0};
  int pointSize = 1;
} drawingState;

std::array<float, 16> identityMatrix()
{
  return {1, 0, 0, 0,
          0, 1, 0, 0,
          0, 0, 1, 0,
          0, 0, 0, 1};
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
    drawingState.type = mode;
    break;
  default:
    setErrCode(SGL_INVALID_ENUM);
  }
}

void sglEnd(void)
{
  if (_currentContext < 0)
    return;
  SGLContext &ctx = _contexts[_currentContext];

  if (drawingState.type == SGL_POINTS)
  {
    for (auto &v : drawingState.vertices)
    {
      int px = v[0];
      int py = v[1];

      putPixel(px, py, ctx);

    }
  }
  else if (drawingState.type == SGL_LINES)
  {
    for (size_t i = 0; i + 1 < drawingState.vertices.size(); i += 2)
    {
      auto &v1 = drawingState.vertices[i];
      auto &v2 = drawingState.vertices[i + 1];
      drawLine((int)v1[0], (int)v1[1],
               (int)v2[0], (int)v2[1],
               ctx);
    }
  }

  drawingState.vertices.clear();
}

void sglVertex4f(float x, float y, float z, float w) {}

void sglVertex3f(float x, float y, float z) {}

void sglVertex2f(float x, float y)
{
  drawingState.vertices.push_back({x, y, 0, 1});
}

void sglCircle(float x, float y, float z, float radius) {}

void sglEllipse(float x, float y, float z, float a, float b) {}

void sglArc(float x, float y, float z, float radius, float from, float to) {}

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
}

void sglPopMatrix(void) {}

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
  std::array<float, 16> mat;
  std::copy(m, m + 16, mat.begin());

  if (ctx.currentMatrixMode == SGL_MODELVIEW)
    ctx.modelViewStack.back() = multiply(ctx.modelViewStack.back(), mat);
  else
    ctx.projectionStack.back() = multiply(ctx.projectionStack.back(), mat);
}

void sglTranslate(float x, float y, float z) {}

void sglScale(float scalex, float scaley, float scalez) {}

void sglRotate2D(float angle, float centerx, float centery) {}

void sglRotateY(float angle) {}

void sglOrtho(float left, float right, float bottom, float top, float near, float far) {}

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
  drawingState.pointSize = 1;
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

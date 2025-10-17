#pragma once

#include <sgl.h>
#include <vector>
#include <sgl_math.h>

//---------------------------------------------------------------------------
// Internal context representation
//---------------------------------------------------------------------------

/// Constants
const int MAX_CONTEXTS = 32;
const int MAX_STACK_DEPTH = 32;

/// Context for drawing
struct SGLContext
{
  // resolution of the context
  int width;
  int height;

  std::vector<float> colorBuffer; // RGB floats
  std::array<float, 3> clearColor;

  // Viewport state
  int vpX, vpY, vpWidth, vpHeight;

  // Matrix stacks
  std::vector<Matrix> modelViewStack;
  std::vector<Matrix> projectionStack;
  sglEMatrixMode currentMatrixMode;

  // flags
  bool depthTest;
  bool isOrtho{};

  Matrix getMVPMatrix()
  {
    Matrix &p = projectionStack.back();
    Matrix &mv = modelViewStack.back();

    return p * mv;
  }
};

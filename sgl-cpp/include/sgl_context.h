#pragma once

#include <sgl.h>
#include <vector>
#include <sgl_math.h>


struct SGLContext {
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

  Matrix getMVPMatrix() {
    return projectionStack.back() * modelViewStack.back();
  }
};

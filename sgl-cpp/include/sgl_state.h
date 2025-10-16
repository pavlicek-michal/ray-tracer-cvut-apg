
#pragma once
#include <sgl.h>
#include <sgl_math.h>
#include <vector>

//---------------------------------------------------------------------------
// Internal state representation
//---------------------------------------------------------------------------
struct SGLState
{
  sglEElementType type = SGL_POINTS;
  std::vector<Vector> vertices;
  std::array<float, 3> currentColor = {255, 255, 255};
  int pointSize = 1;
  bool isDrawing = false;
};

extern SGLState sgl_state; // Declaration only

/**
  Sets the internal error code variable that gets returned by sglGetError().
 */
static inline void setErrCode(sglEErrorCode c);

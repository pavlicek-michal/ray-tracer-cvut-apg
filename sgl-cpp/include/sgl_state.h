
#pragma once

#include <sgl.h>
#include <sgl_math.h>
#include <vector>

static struct {
  sglEElementType type = SGL_POINTS; // current primitive type
  std::vector<Vector> vertices;      // collected vertices (x,y,z,w)
  std::array<float, 3> currentColor = {0, 0, 0};
  int pointSize = 1;
} sgl_state;

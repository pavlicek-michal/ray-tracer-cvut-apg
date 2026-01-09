/**
 * @file sgl_state.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include <sgl.h>
#include <sgl_math.h>
#include <vector>

#include "sgl_context.h"

struct SGLState {
	sglEElementType type = SGL_POINTS;
	std::vector<Vector> vertices;
	std::array<float, 3> currentColor = {255, 255, 255};
	int pointSize = 1;
	bool isDrawing = false;
};

//---------------------------------------------------------------------------
// Internal state representation
//---------------------------------------------------------------------------¨
extern SGLState sgl_state;
extern std::vector<SGLContext> _contexts; // list of all contexts
extern int _currentContext;
extern sglEErrorCode _libStatus;

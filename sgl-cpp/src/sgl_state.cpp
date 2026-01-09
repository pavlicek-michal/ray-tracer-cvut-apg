/**
 * @file sgl_state.cpp
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include "sgl_state.h"

// ---------------------------------------------------------------------------
// Internal state
// ---------------------------------------------------------------------------
SGLState sgl_state;
std::vector<SGLContext> _contexts; // list of all contexts
int _currentContext = -1;

KDStrategy KDstrat = KDStrategy::None;
bool useGPU = true;

/// Current error code.
sglEErrorCode _libStatus = SGL_NO_ERROR;
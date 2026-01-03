#include "sgl_state.h"

// ---------------------------------------------------------------------------
// Internal state
// ---------------------------------------------------------------------------
SGLState sgl_state;
std::vector<SGLContext> _contexts; // list of all contexts
int _currentContext = -1;
bool useGPU = false;

/// Current error code.
sglEErrorCode _libStatus = SGL_NO_ERROR;
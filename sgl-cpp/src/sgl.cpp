//---------------------------------------------------------------------------
// @file sgl.cpp
// @brief Implementation of HWI for the course APG @ CVUT FEL
// @authors
//     Samuel Manik (maniksam@student.cvut.cz)
//     Michal Pavlíček (pavlim63@student.cvut.cz)
// @date 2025-10-16
// This file contains the internal state and function logic for the SGL API
// defined in sgl.h.
//---------------------------------------------------------------------------
#define _USE_MATH_DEFINES
#include "sgl.h"
#include "sgl_context.h"
#include "sgl_draw.h"
#include "sgl_math.h"
#include "sgl_rasterizer.h"
#include "sgl_state.h"
#include "sgl_transform.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <vector>

// ---------------------------------------------------------------------------
// Internal state
// ---------------------------------------------------------------------------
SGLState sgl_state;
static std::vector<SGLContext> _contexts; // list of all contexts
static int _currentContext = -1;

/// Current error code.
static sglEErrorCode _libStatus = SGL_NO_ERROR;

//---------------------------------------------------------------------------
// setErrCode()
//---------------------------------------------------------------------------
static inline void setErrCode(sglEErrorCode c) { _libStatus = c; }

//---------------------------------------------------------------------------
// sglGetError()
//---------------------------------------------------------------------------
sglEErrorCode sglGetError(void) {
	sglEErrorCode ret = _libStatus;
	_libStatus = SGL_NO_ERROR;
	return ret;
}

//---------------------------------------------------------------------------
// sglGetErrorString()
//---------------------------------------------------------------------------
const char* sglGetErrorString(sglEErrorCode error) {
	static const char* errStringTable[] = {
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

	return errStringTable[(int)error];
}

//---------------------------------------------------------------------------
// Initialization functions
//---------------------------------------------------------------------------

void sglInit(void) {
	setErrCode(SGL_NO_ERROR);
	_contexts.clear();
	_currentContext = -1;
	sgl_state = SGLState();
}

void sglFinish(void) {
	_contexts.clear();
	_contexts.shrink_to_fit();
	_currentContext = -1;
}

int sglCreateContext(int width, int height) {
	// Checks whether maximum number of contexts was reached (default 32)
	if (_contexts.size() >= MAX_CONTEXTS) {
		setErrCode(SGL_OUT_OF_RESOURCES);
		return -1;
	}

	if (width <= 0 || height <= 0) {
		setErrCode(SGL_INVALID_VALUE);
		return -1;
	}

	try {
		SGLContext ctx = SGLContext();
		ctx.width = width;
		ctx.height = height;

		ctx.colorBuffer.resize(width * height * 3);
		ctx.clearColor = {0, 0, 0};
		ctx.modelViewStack.push(IDENTITY);
		ctx.projectionStack.push(IDENTITY);

		_contexts.push_back(std::move(ctx));
		return (int)_contexts.size() - 1;
	} catch (const std::bad_alloc&) {
		setErrCode(SGL_OUT_OF_MEMORY);
		return -1;
	} catch (const std::length_error&) {
		setErrCode(SGL_OUT_OF_MEMORY);
		return -1;
	}
}

void sglDestroyContext(int id) {
	// such context does not exist
	if (id < 0 || id >= (int)_contexts.size()) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}

	// context is currently in use
	if (_currentContext == id) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	_contexts.erase(_contexts.begin() + id);
}

void sglSetContext(int id) {
	// such context does not exist
	if (id < 0 || id >= (int)_contexts.size()) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}

	_currentContext = id;
}

int sglGetContext(void) {
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return -1;
	}

	return _currentContext;
}

float* sglGetColorBufferPointer() {
	if (_currentContext < 0)
		return nullptr;
	SGLContext& ctx = _contexts[_currentContext];
	return ctx.colorBuffer.data();
}

//---------------------------------------------------------------------------
// Drawing functions
//---------------------------------------------------------------------------

void sglClearColor(float r, float g, float b, float a) {
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// sglClearColor called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	_contexts[_currentContext].clearColor = {r, g, b};
}

void sglClear(unsigned what) {
	const unsigned VALID_BITS = SGL_COLOR_BUFFER_BIT | SGL_DEPTH_BUFFER_BIT;

	// invalid bits in the bitmask
	if (what & ~VALID_BITS) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// sglClear called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	const size_t bufferSize = ctx.colorBuffer.size();
	const float r = ctx.clearColor[0];
	const float g = ctx.clearColor[1];
	const float b = ctx.clearColor[2];
	float* buffer = ctx.colorBuffer.data();

	if (what & SGL_COLOR_BUFFER_BIT) {
		for (size_t i = 0; i < bufferSize; i += 3) {
			buffer[i] = r;
			buffer[i + 1] = g;
			buffer[i + 2] = b;
		}
	}
	if (what & SGL_DEPTH_BUFFER_BIT && ctx.depthTest) {
		std::fill(ctx.depthBuffer.begin(), ctx.depthBuffer.end(), INFINITY);
	}
}

void sglBegin(sglEElementType mode) {
	// invalid mode
	if (mode <= 0 || mode >= SGL_LAST_ELEMENT_TYPE) {
		setErrCode(SGL_INVALID_ENUM);
		return;
	}
	// sglBegin called within another sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	sgl_state.vertices.clear();
	sgl_state.vertices.reserve(128);

	// useful for checking whether sglClear is being called between
	// sglBegin/sglEnd
	sgl_state.isDrawing = true;
	sgl_state.type = mode;
}

// sglEnd should:
//  * apply MVP matrices to all vertices
//  * rasterize using transformed vertices
//  * clear the buffer
void sglEnd(void) {
	// sglEnd called without a corresponding sglBegin
	if (!sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];

	// store geometry instead of rasterizing
	if (ctx.inScene) {
		if (sgl_state.type == SGL_POLYGON || sgl_state.type == SGL_TRIANGLES) {
			// fan triangulation
			if (sgl_state.vertices.size() >= 3) {
				Vector& v0 = sgl_state.vertices[0];
				for (size_t i = 1; i < sgl_state.vertices.size() - 1; ++i) {
					Vector& v1 = sgl_state.vertices[i];
					Vector& v2 = sgl_state.vertices[i + 1];
					ctx.objects.push_back(std::make_unique<Triangle>(
					    v0, v1, v2, ctx.currentMaterial));
				}
			}
		}
		// Reset state
		sgl_state.vertices.clear();
		sgl_state.isDrawing = false;
		return;
	}

	applyMVPtoVertices(ctx, sgl_state.vertices);

	switch (sgl_state.type) {
	case SGL_POINTS:
		SGLRasterizer::points(ctx, sgl_state.vertices);
		break;
	case SGL_LINES:
		SGLRasterizer::lines(ctx, sgl_state.vertices);
		break;
	case SGL_LINE_STRIP:
		SGLRasterizer::lineStrip(ctx, sgl_state.vertices);
		break;
	case SGL_LINE_LOOP:
		SGLRasterizer::lineLoop(ctx, sgl_state.vertices);
		break;
	case SGL_TRIANGLES:
		SGLRasterizer::triangles(ctx, sgl_state.vertices);
		break;
	case SGL_POLYGON:
		SGLRasterizer::polygon(ctx, sgl_state.vertices);
		break;
	default:
		setErrCode(SGL_INVALID_ENUM);
	}

	sgl_state.vertices.clear();
	sgl_state.isDrawing = false;
}

void sglVertex4f(float x, float y, float z, float w) {}

void sglVertex3f(float x, float y, float z) {
	sgl_state.vertices.push_back({x, y, z, 1});
}

void sglVertex2f(float x, float y) {
	sgl_state.vertices.push_back({x, y, 0, 1});
}

void sglCircle(float x, float y, float z, float radius) {
	// negative radius
	if (radius < 0.0f) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// called within sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	auto& ctx = _contexts[_currentContext];

	// mvp transforming the center
	Vector center = {x, y, z, 1};
	applyMVPtoVertex(ctx, center);

	// now we need to find the determinant of the whole pipeline matrix as
	// described in sgl.h
	Matrix viewport_m = IDENTITY;
	viewport_m[0] = ctx.vpWidth / 2.0f;
	viewport_m[5] = ctx.vpHeight / 2.0f;
	const Matrix& p = ctx.projectionStack.top();
	const Matrix& mv = ctx.modelViewStack.top();
	Matrix final_m = viewport_m * (p * mv);

	float determinant = final_m[0] * final_m[5] - final_m[1] * final_m[4];
	float scale_factor = std::sqrt(fabs(determinant));
	float screen_radius = radius * scale_factor;

	// center in screen coordinates
	circleBresenham(ctx, center.x, center.y, screen_radius);
}

void sglEllipse(float x, float y, float z, float a, float b) {
	// negative semiaxis
	if (a <= 0.0f || b <= 0.0f) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// called within sglBegin/sglEnd
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	auto& ctx = _contexts[_currentContext];
	SGLRasterizer::ellipse(ctx, x, y, z, a, b);
}

void sglArc(float x, float y, float z, float radius, float from, float to) {
	// negative radius
	if (radius <= 0.0f) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// no called within sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	auto& ctx = _contexts[_currentContext];
	SGLRasterizer::arc(ctx, x, y, z, radius, from, to);
}

//---------------------------------------------------------------------------
// Transform functions
//---------------------------------------------------------------------------

void sglMatrixMode(sglEMatrixMode mode) {
	// invalid mode
	if (!(mode == SGL_MODELVIEW || mode == SGL_PROJECTION)) {
		setErrCode(SGL_INVALID_ENUM);
		return;
	}
	// sglMatrixMode called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	_contexts[_currentContext].currentMatrixMode = mode;
}

void sglPushMatrix(void) {
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	auto& ctx = _contexts[_currentContext];
	if (ctx.currentMatrixMode == SGL_MODELVIEW) {
		if (ctx.modelViewStack.size() >= MAX_STACK_DEPTH) {
			setErrCode(SGL_STACK_OVERFLOW);
			return;
		}

		auto top_matrix = ctx.modelViewStack.top();
		ctx.modelViewStack.push(top_matrix);
	} else {
		if (ctx.projectionStack.size() >= MAX_STACK_DEPTH) {
			setErrCode(SGL_STACK_OVERFLOW);
			return;
		}

		auto top_matrix = ctx.projectionStack.top();
		ctx.projectionStack.push(top_matrix);
	}
}

void sglPopMatrix(void) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	auto& ctx = _contexts[_currentContext];
	if (ctx.currentMatrixMode == SGL_MODELVIEW) {
		if (ctx.modelViewStack.size() <= 1) {
			setErrCode(SGL_STACK_UNDERFLOW);
			return;
		}
		ctx.modelViewStack.pop();
	} else {
		if (ctx.projectionStack.size() <= 1) {
			setErrCode(SGL_STACK_UNDERFLOW);
			return;
		}
		ctx.projectionStack.pop();
	}
}

void sglLoadIdentity(void) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	if (ctx.currentMatrixMode == SGL_MODELVIEW) {
		ctx.modelViewStack.top() = IDENTITY;
	} else if (ctx.currentMatrixMode == SGL_PROJECTION) {
		ctx.projectionStack.top() = IDENTITY;
	}
}

void sglLoadMatrix(const float* matrix) {}

void sglMultMatrix(const float* m) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	Matrix mat;
	std::copy(m, m + 16, mat.data.begin());
	Matrix& topMatrix = ctx.currentMatrixMode == SGL_MODELVIEW
	                        ? ctx.modelViewStack.top()
	                        : ctx.projectionStack.top();

	if (ctx.currentMatrixMode == SGL_MODELVIEW)
		ctx.modelViewStack.top() = topMatrix * mat;
	else
		ctx.projectionStack.top() = topMatrix * mat;
}

void sglTranslate(float x, float y, float z) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	Matrix transformation = IDENTITY;
	transformation[12] = x;
	transformation[13] = y;
	transformation[14] = z;
	sglMultMatrix(transformation.getPointer());
}

void sglScale(float scalex, float scaley, float scalez) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	Matrix scale = IDENTITY;
	scale[0] = scalex;
	scale[5] = scaley;
	scale[10] = scalez;
	sglMultMatrix(scale.getPointer());
}

void sglRotate2D(float angle, float centerx, float centery) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	sglTranslate(centerx, centery, 0);
	Matrix rotation = IDENTITY;
	rotation[0] = cos(angle);
	rotation[4] = -sin(angle);
	rotation[1] = sin(angle);
	rotation[5] = cos(angle);

	sglMultMatrix(rotation.getPointer());
	sglTranslate(-centerx, -centery, 0);
}

void sglRotateY(float angle) {
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	float c = cosf(angle);
	float s = sinf(angle);

	Matrix rotation = IDENTITY;

	rotation[0] = c;
	rotation[2] = s;
	rotation[8] = -s;
	rotation[10] = c;

	sglMultMatrix(rotation.getPointer());
}

void sglOrtho(float left, float right, float bottom, float top, float near,
              float far) {
	// invalid parameters
	if (left == right || bottom == top || near == far) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	/*
	  ( 2/(r-l)     0        0       -(r+l)/(r-l) )
	  ( 0        2/(t-b).    0       -(t+b)/(t-b) )
	  ( 0           0     -2/(f-n)   -(f+n)/(f-n) )
	  ( 0           0        0             1      )
	*/
	SGLContext& ctx = _contexts[_currentContext];

	Matrix ortho;
	ortho[0] = 2 / (right - left);
	ortho[5] = 2 / (top - bottom);
	ortho[10] = -2 / (far - near);
	ortho[15] = 1;

	ortho[12] = -(right + left) / (right - left);
	ortho[13] = -(top + bottom) / (top - bottom);
	ortho[14] = -(far + near) / (far - near);

	ctx.isOrtho = true;

	sglMultMatrix(ortho.getPointer());
}

void sglFrustum(float left, float right, float bottom, float top, float near,
                float far) {
	// invalid parameters
	if (left == right || bottom == top || near == far) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	// use standard frustum matrix from apg slides
	Matrix identity;
	identity[0] = (2.0f * near) / (right - left);
	identity[5] = (2.0f * near) / (top - bottom);
	identity[8] = (right + left) / (right - left);
	identity[9] = (top + bottom) / (top - bottom);
	identity[10] = -(far + near) / (far - near);
	identity[11] = -1.0f;
	identity[14] = -(2.0f * far * near) / (far - near);
	identity[15] = 0.0f;

	sglMultMatrix(identity.getPointer());
}

void sglViewport(int x, int y, int width, int height) {
	// invalid parameters
	if (width <= 0 || height <= 0) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	ctx.vpX = x;
	ctx.vpY = y;
	ctx.vpWidth = width;
	ctx.vpHeight = height;
}

//---------------------------------------------------------------------------
// Attribute functions
//---------------------------------------------------------------------------

void sglColor3f(float r, float g, float b) {
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	sgl_state.currentColor = {r, g, b};
}

void sglAreaMode(sglEAreaMode mode) {
	if (_currentContext < 0 || sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	auto& ctx = _contexts[_currentContext];

	switch (mode) {
	case SGL_POINT:
	case SGL_LINE:
	case SGL_FILL:
		ctx.currentAreaMode = mode;
		break;

	default:
		setErrCode(SGL_INVALID_ENUM);
		break;
	}
}

void sglPointSize(float size) {
	// invalid size
	if (size <= 0) {
		setErrCode(SGL_INVALID_VALUE);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	sgl_state.pointSize = size;
}

void sglEnable(sglEEnableFlags cap) {
	// invalid cap enum
	if (!(cap & SGL_DEPTH_TEST)) {
		setErrCode(SGL_INVALID_ENUM);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	if (cap & SGL_DEPTH_TEST) {
		ctx.depthTest = true;
		ctx.depthBuffer.resize(ctx.width * ctx.height);
		std::fill(ctx.depthBuffer.begin(), ctx.depthBuffer.end(), INFINITY);
	}
}

void sglDisable(sglEEnableFlags cap) {
	// invalid cap enum
	if (!(cap & SGL_DEPTH_TEST)) {
		setErrCode(SGL_INVALID_ENUM);
		return;
	}
	// called between sglBegin/sglEnd
	if (sgl_state.isDrawing) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	// no context has been allocated yet
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}

	SGLContext& ctx = _contexts[_currentContext];
	if (cap & SGL_DEPTH_TEST) {
		ctx.depthTest = false;
		ctx.depthBuffer.resize(0);
	}
}

//---------------------------------------------------------------------------
// RayTracing oriented functions
//---------------------------------------------------------------------------

void sglBeginScene() {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];

	// clear objects from previous scene
	ctx.objects.clear();
	ctx.lights.clear();
	ctx.inScene = true;
}

void sglEndScene() {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];
	ctx.inScene = false;
}

void sglSphere(const float x, const float y, const float z,
               const float radius) {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];

	Vector center = {x, y, z, 1.0f};

	center = ctx.modelViewStack.top() * center;

	ctx.objects.push_back(
	    std::make_unique<Sphere>(center, radius, ctx.currentMaterial));
}

void sglMaterial(const float r, const float g, const float b, const float kd,
                 const float ks, const float shine, const float T,
                 const float ior) {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];

	ctx.currentMaterial = Material(r, g, b, kd, ks, shine, T, ior);
}

void sglPointLight(const float x, const float y, const float z, const float r,
                   const float g, const float b) {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];
	ctx.lights.push_back({{x, y, z, 1.0f}, {r, g, b, 0.0f}});
}

Vector phong(const SGLContext& ctx, const Vector& surfacePoint,
             const Vector& surfaceNormal, const Material* material,
             const Vector& cameraPosition) {
	float r = 0, g = 0, b = 0;
	Vector viewDirection = (cameraPosition - surfacePoint).normalize();

	for (const auto& light : ctx.lights) {
		// calculate if the light is visible from the surface point
		bool visible = true;
		Vector surfaceToLight = light.position - surfacePoint;
		float lightDistance = surfaceToLight.length();
		Vector lightDir = surfaceToLight.normalize();

		Ray shadowRay;
		shadowRay.origin = surfacePoint + lightDir * 0.001f;
		shadowRay.direction = lightDir;
		for (auto& object : ctx.objects) {
			std::optional<Hit> currentHit = object->intersect(shadowRay);

			if (currentHit->material == material) {
				continue;
			}

			if (currentHit && currentHit->t > E &&
			    currentHit->t < (lightDistance - E)) {
				visible = false;
				break;
			}
		}

		if (!visible)
			continue;

		Vector lightDirection = (light.position - surfacePoint).normalize();
		float nDotL = dot(surfaceNormal, lightDirection);
		Vector reflectDirection =
		    (surfaceNormal * (2.0f * nDotL) - lightDirection).normalize();

		// Diffuse
		float diffuseFactor = std::max(0.0f, nDotL);
		r += light.intensity.x * material->kd * material->r * diffuseFactor;
		g += light.intensity.y * material->kd * material->g * diffuseFactor;
		b += light.intensity.z * material->kd * material->b * diffuseFactor;

		// Specular
		float rDotV = dot(reflectDirection, viewDirection);
		float specularFactor = std::pow(std::max(0.0f, rDotV), material->shine);
		r += light.intensity.x * material->ks * specularFactor;
		g += light.intensity.y * material->ks * specularFactor;
		b += light.intensity.z * material->ks * specularFactor;
	}

	return {r, g, b, 1.0f};
}

Vector traceRay(SGLContext& ctx, Ray ray, int depth) {
	if (depth >= MAX_DEPTH) {
		return {ctx.clearColor[0], ctx.clearColor[1], ctx.clearColor[2]};
	}

	Vector returnColor;

	// loop through all objects and find first intercept
	std::optional<Hit> closestHit = std::nullopt;
	for (auto& object : ctx.objects) {
		std::optional<Hit> currentHit = object->intersect(ray);
		if (currentHit) {
			if (!closestHit || currentHit->t < closestHit->t) {
				closestHit = currentHit;
			}
		}
	}

	if (!closestHit) {
		return {ctx.clearColor[0], ctx.clearColor[1], ctx.clearColor[2]};
	}

	Vector p = closestHit->point;
	Vector n = closestHit->normal;
	Vector viewPosition = ray.origin;

	Vector hitColor = phong(ctx, p, n, closestHit->material, viewPosition);

	// check if it is mirror
	if (closestHit->material->isReflective()) {
		// reflect the vector
		Vector incoming = (ray.origin - p).normalize();
		Vector reflectedVec = reflect(incoming, n);

		Ray reflectedRay;
		reflectedRay.origin = p + reflectedVec * E;
		reflectedRay.direction = reflectedVec;

		Vector reflectedColor = traceRay(ctx, reflectedRay, depth + 1);
		hitColor.r += reflectedColor.r * closestHit->material->ks;
		hitColor.g += reflectedColor.g * closestHit->material->ks;
		hitColor.b += reflectedColor.b * closestHit->material->ks;
	}

	// check if it is glassy
	if (closestHit->material->isRefractive()) {
		Vector normal = n.normalize();
		Vector incoming = ray.direction;

		float dotProd = dot(incoming, normal);

		float cos, eta;
		if (dotProd < 0) {
			// entering
			cos = -dotProd;
			eta = 1.0f / closestHit->material->ior;
		} else {
			// leaving
			cos = dotProd;
			eta = closestHit->material->ior;
			normal = normal * -1.0f;
		}

		float k = 1.0f - eta * eta * (1.0f - cos * cos);

		if (k >= 0) {
			Vector result =
			    (incoming * eta + normal * (eta * cos - std::sqrt(k)));

			Ray refractedRay;
			refractedRay.origin = p + result * E;
			refractedRay.direction = result.normalize();

			Vector refractedColor = traceRay(ctx, refractedRay, depth + 1);
			hitColor.r += refractedColor.r * closestHit->material->T;
			hitColor.g += refractedColor.g * closestHit->material->T;
			hitColor.b += refractedColor.b * closestHit->material->T;
		}
	}

	return hitColor;
}

void sglRayTraceScene() {
	if (_currentContext < 0) {
		setErrCode(SGL_INVALID_OPERATION);
		return;
	}
	SGLContext& ctx = _contexts[_currentContext];

	// We need to calc the inverse of MVP to get the pixel in NDC to the World
	Matrix MVP = ctx.projectionStack.top() * ctx.modelViewStack.top();
	Matrix inverseMVP = MVP.inverse();

	// Camera also has to be put to World
	Matrix inverseMV = ctx.modelViewStack.top().inverse();
	Vector cameraPos = inverseMV * Vector{0, 0, 0, 1.0f};

	// loop through each pixel of the screen
	int width = ctx.width;
	int height = ctx.height;

	float ndcX, ndcY, ndcZ = -1;
	for (int x = 0; x < width; x++) {
		ndcX = (float)x / (float)width * 2 - 1;
		for (int y = 0; y < height; y++) {
			ndcY = (float)y / (float)height * 2 - 1;

			Vector ndc = {ndcX, ndcY, ndcZ, 1.0f};
			Vector pixelWorldPos = inverseMVP * ndc;
			pixelWorldPos.x /= pixelWorldPos.w;
			pixelWorldPos.y /= pixelWorldPos.w;
			pixelWorldPos.z /= pixelWorldPos.w;
			pixelWorldPos.w = 1.0f;

			// get the vector from camera through the pixel
			Vector dir = (pixelWorldPos - cameraPos).normalize();

			Ray ray;
			ray.direction = dir;
			ray.origin = cameraPos;

			Vector hitColor;

			hitColor = traceRay(ctx, ray, 0);

			int index = (y * width + x) * 3;

			ctx.colorBuffer[index] = std::min(1.0f, hitColor.r);
			ctx.colorBuffer[index + 1] = std::min(1.0f, hitColor.g);
			ctx.colorBuffer[index + 2] = std::min(1.0f, hitColor.b);
		}
	}
}

void sglRasterizeScene() {}

void sglEnvironmentMap(const int width, const int height, float* texels) {}

void sglEmissiveMaterial(const float r, const float g, const float b,
                         const float c0, const float c1, const float c2) {}

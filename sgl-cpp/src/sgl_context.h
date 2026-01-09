/**
 * @file sgl_context.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include "sgl_raytracing.h"
#include <memory>
#include <sgl.h>
#include <sgl_math.h>
#include <stack>
#include <vector>

//---------------------------------------------------------------------------
// Internal context representation
//---------------------------------------------------------------------------

/// Constants
static constexpr int MAX_CONTEXTS = 32;
static constexpr int MAX_STACK_DEPTH = 32;

struct EnvironmentMap {
	int width = -1, height = -1;
	std::vector<float> texels;
};

/// Context for drawing
struct SGLContext {
	// resolution of the context
	int width;
	int height;

	std::vector<float> colorBuffer; // RGB floats
	std::array<float, 3> clearColor;
	std::vector<float> depthBuffer;

	// Viewport state
	int vpX, vpY, vpWidth, vpHeight;

	// Matrix stacks
	std::stack<Matrix> modelViewStack;
	std::stack<Matrix> projectionStack;
	sglEMatrixMode currentMatrixMode;

	// Area mode
	sglEAreaMode currentAreaMode;

	// flags
	bool depthTest = false;
	bool isOrtho = false;

	SGLContext() = default;
	SGLContext(const SGLContext&) = delete;
	SGLContext& operator=(const SGLContext&) = delete;
	SGLContext(SGLContext&&) noexcept = default;
	SGLContext& operator=(SGLContext&&) noexcept = default;

	Matrix getMVPMatrix() {
		Matrix& p = projectionStack.top();
		Matrix& mv = modelViewStack.top();

		return p * mv;
	}

	// Ray Tracing
	std::vector<std::unique_ptr<Object>> objects;
	std::vector<PointLight> lights;
	Material currentMaterial;
	bool inScene = false;

	// environment map
	EnvironmentMap envMap;
};

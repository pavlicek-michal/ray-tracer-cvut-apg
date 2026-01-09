/**
 * @file sgl_transform.cpp
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include <sgl_context.h>
#include <sgl_math.h>
#include <sgl_transform.h>

void toNDC(const SGLContext& ctx, Vector& v) {
	v.x = ctx.vpX + (v.x + 1.0f) * 0.5f * ctx.vpWidth;
	v.y = ctx.vpY + (v.y + 1.0f) * 0.5f * ctx.vpHeight;
}

void applyMVPandViewport(const SGLContext& ctx, std::vector<Vector>& vertices,
                         const Matrix& mvpMatrix) {
	const float sx = ctx.vpX;
	const float sy = ctx.vpY;
	const float sw = ctx.vpWidth * 0.5f;
	const float sh = ctx.vpHeight * 0.5f;

	for (auto& v : vertices) {
		v = mvpMatrix * v;

		if (!ctx.isOrtho && v.w != 0.0f) {
			float invW = 1.0f / v.w;
			v.x = sx + (v.x * invW + 1.0f) * sw;
			v.y = sy + (v.y * invW + 1.0f) * sh;
		} else {
			v.x = sx + (v.x + 1.0f) * sw;
			v.y = sy + (v.y + 1.0f) * sh;
		}
	}
}

void applyMVPtoVertices(const SGLContext& ctx, std::vector<Vector>& vertices) {
	const Matrix& p = ctx.projectionStack.top();
	const Matrix& mv = ctx.modelViewStack.top();
	const Matrix mvpMatrix = p * mv;
	applyMVPandViewport(ctx, vertices, mvpMatrix);
}

void applyMVPtoVertex(const SGLContext& ctx, Vector& v) {
	const Matrix& p = ctx.projectionStack.top();
	const Matrix& mv = ctx.modelViewStack.top();
	const Matrix mvpMatrix = p * mv;
	v = mvpMatrix * v;

	if (v.w > 0 && v.w != 1) {
		v.x /= v.w;
		v.y /= v.w;
		v.z /= v.w;
		v.w = 1;
	}

	toNDC(ctx, v);
}

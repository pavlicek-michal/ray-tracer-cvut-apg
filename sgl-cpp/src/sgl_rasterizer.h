#pragma once
#include "sgl_math.h"
#include "sgl_context.h"
#include <vector>

namespace SGLRasterizer
{
    /**
        Rasterizes points using the current context state for point size and color.
     */
    void points(SGLContext &ctx, const std::vector<Vector> &vertices);
    /**
        Rasterizes lines using the current context state for line drawing.
        Calls drawLine() for each pair of vertices.
    */
    void lines(SGLContext &ctx, const std::vector<Vector> &vertices);
    /**
        Rasterizes a line strip using the current context state for line drawing.
        Calls drawLine() for each pair of consecutive vertices.
    */
    void lineStrip(SGLContext &ctx, const std::vector<Vector> &vertices);
    /**
        Rasterizes a line loop using the current context state for line drawing.
        Calls drawLine() for each pair of consecutive vertices and also
        between the last and the first vertex.
    */
    void lineLoop(SGLContext &ctx, const std::vector<Vector> &vertices);


    // new
    void circle(SGLContext& ctx, float x, float y, float z, float radius);

    //new
    void ellipse(SGLContext& ctx, float x, float y, float z, float a, float b);

    //new
    void arc(SGLContext& ctx, float x, float y, float z, float radius, float from, float to);

    //new
    void triangles(SGLContext& ctx, const std::vector<Vector>& vertices);
    void polygon(SGLContext& ctx, const std::vector<Vector>& vertices);
}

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
}

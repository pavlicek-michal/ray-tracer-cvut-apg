/**
 * @file sgl_rasterizer.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#pragma once

#include "sgl_context.h"
#include "sgl_math.h"
#include <vector>

namespace SGLRasterizer {
/**
    Rasterizes points using the current context state for point size and color.
 */
void points(SGLContext& ctx, const std::vector<Vector>& vertices);
/**
    Rasterizes lines using the current context state for line drawing.
    Calls drawLine() for each pair of vertices.
*/
void lines(SGLContext& ctx, const std::vector<Vector>& vertices);
/**
    Rasterizes a line strip using the current context state for line drawing.
    Calls drawLine() for each pair of consecutive vertices.
*/
void lineStrip(SGLContext& ctx, const std::vector<Vector>& vertices);
/**
    Rasterizes a line loop using the current context state for line drawing.
    Calls drawLine() for each pair of consecutive vertices and also
    between the last and the first vertex.
*/
void lineLoop(SGLContext& ctx, const std::vector<Vector>& vertices);

/**
     Rasterizes a filled, line, or point ellipse.
     Tessellates the ellipse into a polygon and calls the appropriate
     rasterizer (fill, lineLoop, or points) based on the current area mode.
  */
void ellipse(SGLContext& ctx, float x, float y, float z, float a, float b);

/**
     Rasterizes a filled, line, or point arc (pie slice).
     Tessellates the arc into a polygon (with the center) and calls
     the appropriate rasterizer (fill, lineStrip, or points) based
     on the current area mode.
  */
void arc(SGLContext& ctx, float x, float y, float z, float radius, float from,
         float to);

/**
     Rasterizes triangles from a list of vertices.
     Processes vertices in groups of three. For each triangle,
     it calls the appropriate rasterizer (drawFilledTriangle, drawLine, or
   putPixel) based on the current area mode.
  */
void triangles(SGLContext& ctx, const std::vector<Vector>& vertices);

/**
     Rasterizes a filled, line, or point polygon.
     Calls the appropriate rasterizer (fill, lineLoop, or points)
     based on the current area mode.
  */
void polygon(SGLContext& ctx, const std::vector<Vector>& vertices);

/**
     Fills a polygon using an optimized scanline algorithm.
  */
void fill(SGLContext& ctx, const std::vector<Vector>& vertices);
} // namespace SGLRasterizer

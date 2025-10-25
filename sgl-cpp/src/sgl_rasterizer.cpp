
#include "sgl_rasterizer.h"
#include "sgl_state.h" 
#include "sgl_draw.h"  

namespace SGLRasterizer {

    void points(SGLContext& ctx, const std::vector<Vector>& vertices) {
        int size = std::max(1, (int)sgl_state.pointSize);
        int offset = size / 2;

        for (const auto& v : vertices) {
            int cx = (int)v.x;
            int cy = (int)v.y;
            for (int y = cy - offset; y <= cy + offset; ++y)
                for (int x = cx - offset; x <= cx + offset; ++x)
                    putPixel(ctx, x, y);
        }
    }

    void lines(SGLContext& ctx, const std::vector<Vector>& vertices) {
        for (std::size_t i = 0; i + 1 < vertices.size(); i += 2)
            drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                (int)vertices[i + 1].x, (int)vertices[i + 1].y);
    }

    void lineStrip(SGLContext& ctx, const std::vector<Vector>& vertices) {
        for (std::size_t i = 0; i + 1 < vertices.size(); ++i)
            drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                (int)vertices[i + 1].x, (int)vertices[i + 1].y);
    }

    void lineLoop(SGLContext& ctx, const std::vector<Vector>& vertices) {
        for (std::size_t i = 0; i < vertices.size(); ++i)
            drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                (int)vertices[(i + 1) % vertices.size()].x,
                (int)vertices[(i + 1) % vertices.size()].y);
    }

    //new
    void circle(SGLContext& ctx, float x, float y, float z, float radius) {
    };

    //new
    void ellipse(SGLContext& ctx, float x, float y, float z, float a, float b) {
    };

    //new
    void arc(SGLContext& ctx, float x, float y, float z, float radius, float from, float to) {
    };


    void triangles(SGLContext& ctx, const std::vector<Vector>& vertices) {
        // Process vertices in groups of 3
        for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
            const auto& v1 = vertices[i];
            const auto& v2 = vertices[i + 1];
            const auto& v3 = vertices[i + 2];

            switch (ctx.currentAreaMode) {
            case SGL_FILL:
                drawFilledTriangle(ctx, v1, v2, v3);
                break;
            case SGL_LINE:
                drawLine(ctx, v1.x, v1.y, v2.x, v2.y);
                drawLine(ctx, v2.x, v2.y, v3.x, v3.y);
                drawLine(ctx, v3.x, v3.y, v1.x, v1.y);
                break;
            case SGL_POINT:
                putPixel(ctx, v1.x, v1.y);
                putPixel(ctx, v2.x, v2.y);
                putPixel(ctx, v3.x, v3.y);
                break;
            }
        }
    }
    void polygon(SGLContext& ctx, const std::vector<Vector>& vertices) {
        // A polygon must have at least 3 vertices to be drawn.
        if (vertices.size() < 3) {
            return;
        }

        switch (ctx.currentAreaMode) {
        case SGL_FILL:
            //idk
            break;

        case SGL_LINE:
            lineLoop(ctx, vertices);
            break;

        case SGL_POINT:
            for (const auto& v : vertices) {
                putPixel(ctx, v.x, v.y);
            }
            break;
        }
    }
}

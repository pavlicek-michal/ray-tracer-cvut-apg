
#include "sgl_rasterizer.h"
#include "sgl_state.h" 
#include "sgl_draw.h"  

namespace SGLRasterizer {

void points(SGLContext &ctx, const std::vector<Vector> &vertices) {
    int size = std::max(1, (int)sgl_state.pointSize);
    int offset = size / 2;

    for (const auto &v : vertices) {
        int cx = (int)v.x;
        int cy = (int)v.y;
        for (int y = cy - offset; y <= cy + offset; ++y)
            for (int x = cx - offset; x <= cx + offset; ++x)
                putPixel(ctx, x, y);
    }
}

void lines(SGLContext &ctx, const std::vector<Vector> &vertices) {
    for (std::size_t i = 0; i + 1 < vertices.size(); i += 2)
        drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                 (int)vertices[i + 1].x, (int)vertices[i + 1].y);
}

void lineStrip(SGLContext &ctx, const std::vector<Vector> &vertices) {
    for (std::size_t i = 0; i + 1 < vertices.size(); ++i)
        drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                 (int)vertices[i + 1].x, (int)vertices[i + 1].y);
}

void lineLoop(SGLContext &ctx, const std::vector<Vector> &vertices) {
    for (std::size_t i = 0; i < vertices.size(); ++i)
        drawLine(ctx, (int)vertices[i].x, (int)vertices[i].y,
                 (int)vertices[(i + 1) % vertices.size()].x,
                 (int)vertices[(i + 1) % vertices.size()].y);
}

} 

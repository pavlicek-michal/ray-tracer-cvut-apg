

#pragma once
#include "sgl_math.h"
#include "sgl_context.h"
#include <vector>

namespace SGLRasterizer {

void points(SGLContext &ctx, const std::vector<Vector> &vertices);
void lines(SGLContext &ctx, const std::vector<Vector> &vertices);
void lineStrip(SGLContext &ctx, const std::vector<Vector> &vertices);
void lineLoop(SGLContext &ctx, const std::vector<Vector> &vertices);

} 


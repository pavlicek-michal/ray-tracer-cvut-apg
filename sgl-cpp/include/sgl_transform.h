#include <sgl_math.h>
#include <sgl_context.h>

void applyMVPtoVertices(SGLContext &ctx, std::vector<Vector> &vertices);
void toNDC(SGLContext &ctx, Vector &v);
Vector applyMVPtoVertex(SGLContext &ctx, Vector v);

#include <sgl_math.h>
#include <sgl_context.h>

void applyMVPtoVertices(const SGLContext &ctx, std::vector<Vector> &vertices);
void toNDC(const SGLContext &ctx, Vector &v);
void applyMVPtoVertex(const SGLContext &ctx, Vector &v);

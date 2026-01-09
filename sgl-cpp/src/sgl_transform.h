/**
 * @file sgl_transform.h
 * @author Michal Pavlíček pavlim63@cvut.cz
 */

#include <sgl_context.h>
#include <sgl_math.h>

/**
    Applies the Model-View-Projection transformation to a list of vertices.
    The transformed vertices are in homogeneous coordinates.
 */
void applyMVPtoVertices(const SGLContext& ctx, std::vector<Vector>& vertices);
/**
    Converts a vertex from homogeneous coordinates to NDC (perspective divide).
 */
void toNDC(const SGLContext& ctx, Vector& v);
/**
    Applies the Model-View-Projection transformation to a single vertex.
    The transformed vertex is in homogeneous coordinates.
 */
void applyMVPtoVertex(const SGLContext& ctx, Vector& v);

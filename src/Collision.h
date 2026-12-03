#ifndef COLLISION_H
#define COLLISION_H

#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>

/*
Voxel collision helpers.

World layout: a block with global index g occupies world space
[g * BLOCK_SIZE - BLOCK_HALF, g * BLOCK_SIZE + BLOCK_HALF) on each axis
(see Chunk::CreateCube - blocks are drawn centred on 2 * index with
half-size 1).

This header only depends on glm so it can be tested without OpenGL.
*/

namespace Collision {

constexpr float BLOCK_SIZE = 2.0f; // matches Block::BLOCK_RENDER_SIZE
constexpr float BLOCK_HALF = BLOCK_SIZE / 2.0f;
// gap kept between a box and a block face so that a box resting flush
// against a block is not considered to overlap it
constexpr float EPS = 1e-3f;

// global block index containing world coordinate p
inline int worldToBlock(float p) {
    return (int)std::floor((p + BLOCK_HALF) / BLOCK_SIZE);
}

// world coordinate of the low / high face of block layer g
inline float blockMinFace(int g) { return g * BLOCK_SIZE - BLOCK_HALF; }
inline float blockMaxFace(int g) { return g * BLOCK_SIZE + BLOCK_HALF; }

// Moves the axis-aligned box (center, halfExtents) along a single axis by
// delta, stopping at the first solid block layer in its path. Blocks the box
// already overlaps are ignored so an embedded box can still escape.
// Returns true if the movement was blocked.
template <class IsSolid>
bool sweepAxis(glm::vec3 &center, glm::vec3 halfExtents, int axis,
               float delta, IsSolid &isSolid) {
    if (delta == 0.0f) {
        return false;
    }

    // block span covered by the box on the two other axes
    int a1 = (axis + 1) % 3;
    int a2 = (axis + 2) % 3;
    int lo1 = worldToBlock(center[a1] - halfExtents[a1] + EPS);
    int hi1 = worldToBlock(center[a1] + halfExtents[a1] - EPS);
    int lo2 = worldToBlock(center[a2] - halfExtents[a2] + EPS);
    int hi2 = worldToBlock(center[a2] + halfExtents[a2] - EPS);

    auto layerSolid = [&](int g) {
        for (int i = lo1; i <= hi1; i++) {
            for (int j = lo2; j <= hi2; j++) {
                int c[3];
                c[axis] = g;
                c[a1] = i;
                c[a2] = j;
                if (isSolid(c[0], c[1], c[2])) {
                    return true;
                }
            }
        }
        return false;
    };

    if (delta > 0.0f) {
        float lead = center[axis] + halfExtents[axis];
        float target = lead + delta;
        // first layer entirely ahead of the leading face
        int first = (int)std::ceil((lead + BLOCK_HALF) / BLOCK_SIZE);
        // last layer whose low face is before the target
        int last = (int)std::ceil((target + BLOCK_HALF) / BLOCK_SIZE) - 1;
        for (int g = first; g <= last; g++) {
            if (layerSolid(g)) {
                float stop = std::max(lead, blockMinFace(g) - EPS);
                center[axis] += stop - lead;
                return true;
            }
        }
    } else {
        float lead = center[axis] - halfExtents[axis];
        float target = lead + delta;
        // first layer entirely behind the leading face
        int first = (int)std::floor((lead - BLOCK_HALF) / BLOCK_SIZE);
        // last layer whose high face is after the target
        int last = (int)std::floor((target - BLOCK_HALF) / BLOCK_SIZE) + 1;
        for (int g = first; g >= last; g--) {
            if (layerSolid(g)) {
                float stop = std::min(lead, blockMaxFace(g) + EPS);
                center[axis] += stop - lead;
                return true;
            }
        }
    }

    center[axis] += delta;
    return false;
}

// Moves the box by delta against the voxel world, one axis at a time
// (Y, then X, then Z) so the box slides along floors and walls.
// isSolid(int gx, int gy, int gz) -> bool reports whether a block is solid.
// The sweep checks every block layer crossed, so fast movement cannot
// tunnel through thin walls. Returns which axes were blocked.
template <class IsSolid>
glm::bvec3 moveAndCollide(glm::vec3 &center, glm::vec3 halfExtents,
                          glm::vec3 delta, IsSolid isSolid) {
    glm::bvec3 blocked(false);
    blocked.y = sweepAxis(center, halfExtents, 1, delta.y, isSolid);
    blocked.x = sweepAxis(center, halfExtents, 0, delta.x, isSolid);
    blocked.z = sweepAxis(center, halfExtents, 2, delta.z, isSolid);
    return blocked;
}

} // namespace Collision

#endif // COLLISION_H

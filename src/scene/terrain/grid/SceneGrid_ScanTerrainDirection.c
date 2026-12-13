#include "global.h"
#include "scene/motion/scene_actor_terrain.h"
#include "objects/scene_object.h"

static inline u32 SceneGrid_IsCellStop(struct TerrainCell *cell)
{
    u32 flags = cell->flags;
    return flags & 0x80;
}

/* Directional height scan; stopping relies on terrain flag 0x80. */
s32 SceneGrid_ScanTerrainDirection(s32 start, s32 angle)
{
    s32 direction = ((angle + 32) >> 6) & 3;
    s32 height = SceneActorTerrain_GetCell(start)->shapeAndHeight & 15;
    s32 cell = start;
    s32 best = 0;
    s32 next;
    s32 nextHeight;
    switch (direction) {
        case 0:
            for (;;) {
                next = cell + 1;
                nextHeight = SceneActorTerrain_GetCell(next)->shapeAndHeight & 15;
                if (SceneGrid_IsCellStop(SceneActorTerrain_GetCell(next))) {
                    if (best)
                        return best;
                    return cell;
                }
                if (nextHeight != height) {
                    if (best)
                        return best;
                    best = cell;
                } else {
                    best = next;
                }
                cell++;
            }
        case 1:
            for (;;) {
                next = cell + SceneActorTerrain_Width();
                nextHeight = SceneActorTerrain_GetCell(next)->shapeAndHeight & 15;
                if (SceneGrid_IsCellStop(SceneActorTerrain_GetCell(next))) {
                    if (best)
                        return best;
                    return cell;
                }
                if (nextHeight != height) {
                    if (best)
                        return best;
                    best = cell;
                } else {
                    best = next;
                }
                cell += SceneActorTerrain_Width();
            }
        case 2:
            for (;;) {
                next = cell - 1;
                nextHeight = SceneActorTerrain_GetCell(next)->shapeAndHeight & 15;
                if (SceneGrid_IsCellStop(SceneActorTerrain_GetCell(next))) {
                    if (best)
                        return best;
                    return cell;
                }
                if (nextHeight != height) {
                    if (best)
                        return best;
                    best = cell;
                } else {
                    best = next;
                }
                cell--;
            }
        case 3:
            for (;;) {
                next = cell - SceneActorTerrain_Width();
                nextHeight = SceneActorTerrain_GetCell(next)->shapeAndHeight & 15;
                if (SceneGrid_IsCellStop(SceneActorTerrain_GetCell(next))) {
                    if (best)
                        return best;
                    return cell;
                }
                if (nextHeight != height) {
                    if (best)
                        return best;
                    best = cell;
                } else {
                    best = next;
                }
                cell -= SceneActorTerrain_Width();
            }
    }
    return start;
}

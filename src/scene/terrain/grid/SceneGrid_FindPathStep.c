// Moves from one grid cell toward another along walkable cells of equal height
// (row/column scans), writing the next waypoint to *out.
// The `goto done` on the from==to path (not `return 1`) lets cross-jumping merge
// the `*out = center` store into it, as in the ROM.
#include "scene/collision/contact_actor.h"
#include "scene/motion/scene_actor_terrain.h"
// Computes the next waypoint from one position toward another on the terrain grid at the same height using the row/column scans; returns 1 when a point
s32 Math_Atan2(s32, s32);
void SceneGrid_ComputeCellDelta(s32, s32, s32 *, s32 *, s32);
s32 SceneGrid_ScanRows(s32, s32, s32, s32, s32);
s32 SceneGrid_ScanColumns(s32, s32, s32, s32, s32);
s32 SceneGrid_ResolveEndpoint(struct ContactPosition *, struct ContactPosition *, s32, s32);
s32 SceneGrid_ScanTerrainDirection(s32, s32);
s32 SceneGrid_FindPathStep(struct ContactPosition *out, const struct ContactPosition *from,
                 struct ContactPosition *to, s32 rowsFirst, s32 follow)
{
    s32 fromIndex, toIndex, angle, height, column, row, result, first;
    s32 columnDelta, rowDelta;
    struct ContactPosition center, delta;
    if (!gTerrainMap)
        return 0;
    fromIndex = SceneActorTerrain_GetCellIndex(from);
    toIndex = SceneActorTerrain_GetCellIndex(to);
    height = SceneActorTerrain_GetCell(fromIndex)->shapeAndHeight & 15;
    if (height * 256 != to->y)
        return 0;
    if (fromIndex == toIndex) {
        *out = *to;
        goto done;
    }
    SceneActorTerrain_GetCenter(fromIndex, &center);
    SceneActorTerrain_Subtract(&delta, &center, from);
    if (delta.x * delta.x + delta.z * delta.z != 0) {
        *out = center;
        return 1;
    }
    SceneActorTerrain_Subtract(&center, to, from);
    angle = Math_Atan2(center.x, center.z);
    SceneGrid_ComputeCellDelta(fromIndex, toIndex, &columnDelta, &rowDelta, angle);
    column = Mod(fromIndex, SceneActorTerrain_Width()) - 5;
    row = Div(fromIndex, SceneActorTerrain_Width()) - 8;
    if (rowsFirst == 0) {
        if (rowDelta) {
            first = result = SceneGrid_ScanRows(column, row, fromIndex, height, rowDelta);
            if (result < 0) {
                result = SceneGrid_ScanColumns(column, row, fromIndex, height, columnDelta);
                if (result < 0) {
                    if (SceneGrid_ResolveEndpoint(out, to, result, first) == -1)
                        return 1;
                    return 0;
                }
            }
        } else {
            result = SceneGrid_ScanColumns(column, row, fromIndex, height, columnDelta);
            if (result < 0) {
                if (SceneGrid_ResolveEndpoint(out, to, result, result) == -1)
                    return 1;
                return 0;
            }
        }
    } else {
        if (columnDelta) {
            first = result = SceneGrid_ScanColumns(column, row, fromIndex, height, columnDelta);
            if (result < 0) {
                result = SceneGrid_ScanRows(column, row, fromIndex, height, rowDelta);
                if (result < 0) {
                    if (SceneGrid_ResolveEndpoint(out, to, result, first) == -1)
                        return 1;
                    return 0;
                }
            }
        } else {
            result = SceneGrid_ScanRows(column, row, fromIndex, height, rowDelta);
            if (result < 0) {
                if (SceneGrid_ResolveEndpoint(out, to, result, result) == -1)
                    return 1;
                return 0;
            }
        }
    }
    if (result == toIndex) {
        if (follow == 1) {
            result = SceneGrid_ScanTerrainDirection(result, angle);
            SceneActorTerrain_GetCenter(result, out);
            *to = *out;
        } else
            *out = *to;
        return 1;
    }
    SceneActorTerrain_GetCenter(result, out);
done:
    return 1;
}

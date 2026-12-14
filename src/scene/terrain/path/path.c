#include "scene/terrain/terrain_sampling.h"
#include "scene/terrain/path.h"
#include "scene/motion/scene_actor_route.h"
#include "engine/engine.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "engine/ram.h"
#include "link/wireless/random.h"

int abs(int);

struct SceneActorRoutePoint *Route_GetNextPoint(struct SceneActorRouteCursor *cursor)
{
    s32 next;
    struct SceneActorRouteDefinition *definition;
    u8 *base;
    next = cursor->pointIndex;
    next++;
    definition = cursor->definition;
    if (next >= definition->pointCount)
        next = 0;
    base = gTerrainMap->routes;
    return (struct SceneActorRoutePoint *)(base + definition->pointOffset +
                                           next * sizeof(struct SceneActorRoutePoint));
}

extern s16 gSineTable[];

s32 Math_Atan2(s32, s32);

static inline s32 scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

s32 Route_GetMovementTowardCurrentPoint(struct SceneActorRouteCursor *ctx, s16 *pos, s16 *out,
                                        u8 *dir, u32 rangeX, u32 rangeZ, s32 speed)
{
    struct TerrainProbe probe;
    s32 dx, dz;
    u8 angle;

    probe.x = ctx->point->x;
    probe.z = ctx->point->z;
    dx = (s16)probe.x - pos[0];
    dz = (s16)probe.z - pos[2];
    angle = Math_Atan2(dx, dz);
    *dir = angle;
    if (abs(dx) <= rangeX && abs(dz) <= rangeZ) {
        out[0] = dx;
        out[2] = dz;
        return 1;
    }
    out[0] = scale(gSineTable[(angle + 0x40) & 0xff] * speed);
    out[2] = scale(gSineTable[angle] * speed);
    return 0;
}

struct SceneActorRouteDefinition *Path_GetDefinition(u32 i)
{
    struct PathResource *resource = gTerrainMap->routes;
    return i < resource->count ? &resource->definitions[i] : 0;
}

struct SceneActorRoutePoint *Path_GetPointData(struct SceneActorRouteDefinition *definition)
{
    u8 *base = gTerrainMap->routes;
    return (struct SceneActorRoutePoint *)(base + definition->pointOffset);
}

u16 Terrain_GetHeightAt(void *);

void Path_GetPointPosition(struct Pos16 *out, struct SceneActorRoutePoint *points, u32 index)
{
    struct SceneActorRoutePoint *point = &points[index];
    out->x = point->x;
    out->z = point->z;
    out->y = Terrain_GetHeightAt(out);
}

u32 Path_GetPointFacing(struct SceneActorRoutePoint *points, u32 index)
{
    return points[index].nodeAndFacing >> 8;
}

u32 Path_GetPointNodeId(struct SceneActorRoutePoint *points, u32 index)
{
    return points[index].nodeAndFacing & 255;
}

/* Path_GetPointHeightOffset: Extracts the point's low attribute nibble as a fixed-point height offset tentatively */

u32 Path_GetPointHeightOffset(struct SceneActorRoutePoint *points, s32 i)
{
    return (points[i].attributes & 15) << 8;
}

/* Path_GetPointActionKind: Extracts the high attribute nibble used to select point arrival behavior */

u32 Path_GetPointActionKind(struct SceneActorRoutePoint *points, s32 i)
{
    return points[i].attributes >> 4;
}

void Route_GetCurrentPointXZ(struct Pos16 *destination, struct SceneActorRouteCursor *cursor)
{
    struct SceneActorRoutePoint *point = cursor->point;
    destination->x = point->x;
    destination->z = point->z;
}

u32 Route_GetCurrentPointFacing(struct SceneActorRouteCursor *cursor)
{
    return cursor->point->nodeAndFacing >> 8;
}

u32 Route_GetCurrentPointNodeId(struct SceneActorRouteCursor *cursor)
{
    return cursor->point->nodeAndFacing & 255;
}

s32 Path_GetPointPositionById(struct Pos16 *out, u32 path, u32 point)
{
    struct SceneActorRoutePoint *data = Path_GetPointData(Path_GetDefinition(path));
    s32 result;
    if (data) {
        Path_GetPointPosition(out, data, point);
        result = 0;
    } else {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        result = -1;
    }
    return result;
}

s32 Path_GetPointFacingById(s32 path, s32 point)
{
    void *data = Path_GetPointData(Path_GetDefinition(path));
    s32 result;
    if (data != NULL)
        result = Path_GetPointFacing(data, point);
    else
        result = 0;
    return result;
}

s32 Path_GetPointNodeIdById(s32 path, s32 point)
{
    void *data = Path_GetPointData(Path_GetDefinition(path));
    s32 result;
    if (data != NULL)
        result = Path_GetPointNodeId(data, point);
    else
        result = 0;
    return result;
}

s32 Path_GetPointFromScript(void)
{
    struct Pos16 position;
    struct ScriptUtilityReference ref;
    u32 first = Script_GetValue();
    u32 second = Script_GetValue();
    if (Path_GetPointPositionById(&position, first, second) < 0)
        return -1;
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, (s16)position.x);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, (s16)position.y);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, (s16)position.z);
    return 0;
}

union RouteCoordinateWord {
    struct {
        s16 value, padding;
    } coordinate;
    u32 word;
};

struct RouteBoundsPoint {
    union RouteCoordinateWord x, z;
};

u32 SceneActorRoute_IsOutsidePointBounds(struct SceneActorRouteCursor *cursor,
                                         const struct ContactPosition *position, u32 xBound,
                                         u32 zBound)
{
    struct RouteBoundsPoint point;
    s32 dx, dz;
    u32 magnitude;
    point.x.coordinate.value = cursor->point->x;
    point.z.coordinate.value = cursor->point->z;
    {
        const s16 pointZ[1] = {point.z.coordinate.value};
        dx = position->x - point.x.coordinate.value;
        if (dx < 0)
            dx = -dx;
        magnitude = dx;
        if (magnitude > xBound)
            return 1;
        dz = position->z - (s16)pointZ[0];
        magnitude = dz;
        if (dz < 0)
            magnitude = -dz;
        if (magnitude > zBound)
            return 1;
        return 0;
    }
}

s32 Mod(s32, s32);

u8 *TerrainModifiers_FindCellOverride(s32, s32);

s32 Path_PickRandomPoint(struct Pos16 *out, u32 pathId)
{
    struct SceneActorRouteDefinition *def = Path_GetDefinition(pathId);
    s32 point;
    if (def == 0 || def->pointCount == 0) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return -1;
    }
    point = Mod(RANDOM_NEXT(), def->pointCount);
    Path_GetPointPositionById(out, pathId, point);
    Pos16_SnapToTerrain(out);
    return point;
}

s32 Path_SnapToNearestPoint(struct Pos16 *out, struct Pos16 *ref, u32 pathId, s32 unusedDistance)
{
    u32 minDist;
    s32 best = -1;
    struct SceneActorRouteDefinition *def = Path_GetDefinition(pathId);
    s32 i;
    struct SceneActorRoutePoint *data;
    struct Pos16 pos;
    if (!def || !def->pointCount) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    data = Path_GetPointData(def);
    if (!data) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    minDist = best;
    for (i = 0; i < def->pointCount; i++) {
        s32 dx, dz;
        u32 distanceSquared;
        Path_GetPointPosition(&pos, data, i);
        dx = (s16)ref->x - (s16)pos.x;
        dz = (s16)ref->z - (s16)pos.z;
        distanceSquared = dx * dx + dz * dz;
        if (distanceSquared < minDist) {
            best = i;
            minDist = distanceSquared;
            out->x = pos.x;
            out->z = pos.z;
        }
    }
    Pos16_SnapToTerrain(out);
    return best;
}

s32 Path_SnapToFarthestPoint(struct Pos16 *out, struct Pos16 *ref, u32 pathId, s32 unusedDistance)
{
    u32 maxDist;
    s32 best = -1;
    struct SceneActorRouteDefinition *def = Path_GetDefinition(pathId);
    s32 i;
    struct SceneActorRoutePoint *data;
    struct Pos16 pos;
    if (!def || !def->pointCount) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    data = Path_GetPointData(def);
    if (!data) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    maxDist = 0;
    for (i = 0; i < def->pointCount; i++) {
        s32 dx, dz;
        u32 distanceSquared;
        Path_GetPointPosition(&pos, data, i);
        dx = (s16)ref->x - (s16)pos.x;
        dz = (s16)ref->z - (s16)pos.z;
        distanceSquared = dx * dx + dz * dz;
        if (distanceSquared >= maxDist) {
            best = i;
            maxDist = distanceSquared;
            out->x = pos.x;
            out->z = pos.z;
        }
    }
    Pos16_SnapToTerrain(out);
    return best;
}

// confidence=low: selects the nearest path point outside the minimum squared distance.

s32 Path_FindNearestDistantPoint(struct Pos16 *out, struct Pos16 *from, u32 id, u32 minimum)
{
    struct Pos16 point;
    s32 chosen = -1;
    struct SceneActorRouteDefinition *def = Path_GetDefinition(id);
    void *data;
    u32 best;
    s32 i;
    if (!def || !def->pointCount) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return chosen;
    }
    data = Path_GetPointData(def);
    if (!data) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return chosen;
    }
    Path_GetPointPosition(&point, data, 0);
    out->x = point.x;
    out->z = point.z;
    best = 0xFFFFFFFF;
    for (i = 0; i < def->pointCount; i++) {
        s32 x, z;
        u32 distance;
        Path_GetPointPosition(&point, data, i);
        x = (s16)from->x - (s16)point.x;
        z = (s16)from->z - (s16)point.z;
        distance = x * x + z * z;
        if (distance < best && distance >= minimum) {
            chosen = i;
            best = distance;
            out->x = point.x;
            out->z = point.z;
        }
    }
    Pos16_SnapToTerrain(out);
    return chosen;
}

s32 Path_SnapToRandomFarPoint(struct Pos16 *out, struct Pos16 *ref, u32 pathId, u32 minDist)
{
    struct SceneActorRouteDefinition *def = Path_GetDefinition(pathId);
    s32 start, i;
    struct Pos16 pos;
    if (!def || !def->pointCount) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return -1;
    }
    start = Mod(RANDOM_NEXT(), def->pointCount);
    for (i = start; i < start + def->pointCount; i++) {
        s32 dx, dz;
        s32 index = Mod(i, def->pointCount);
        Path_GetPointPositionById(&pos, pathId, index);
        dx = (s16)ref->x - (s16)pos.x;
        dz = (s16)ref->z - (s16)pos.z;
        if ((u32)(dx * dx + dz * dz) >= minDist) {
            out->x = pos.x;
            out->z = pos.z;
            Pos16_SnapToTerrain(out);
            return index;
        }
    }
    return start;
}

// The random table is addressed by RANDOM_TABLE_ADDR here; the gRandomTable symbol changes
// reload order and register choice in the loop.

static inline u8 PosInBox(struct Pos16 *p, struct Pos16 *lo, struct Pos16 *hi)
{
    if (!((s16)p->x >= (s16)lo->x && (s16)p->x <= (s16)hi->x))
        return FALSE;
    if ((s16)p->z >= (s16)lo->z && (s16)p->z <= (s16)hi->z)
        return TRUE;
    return FALSE;
}

s32 Path_SnapToRandomPointInBox(struct Pos16 *out, struct Pos16 *lo, struct Pos16 *hi, u32 pathId)
{
    s32 best = -1;
    struct SceneActorRouteDefinition *def = Path_GetDefinition(pathId);
    struct SceneActorRoutePoint *data;
    s32 start, i;
    struct Pos16 pos;
    if (!def || !def->pointCount) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    data = Path_GetPointData(def);
    if (!data) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        return best;
    }
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    start = Mod(((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex], def->pointCount);
    Path_GetPointPosition(&pos, data, 0);
    out->x = pos.x;
    out->z = pos.z;
    for (i = start; i < start + def->pointCount; i++) {
        s32 idx = Mod(i, def->pointCount);
        Path_GetPointPosition(&pos, data, idx);
        if (PosInBox(&pos, lo, hi)) {
            best = idx;
            out->x = pos.x;
            out->z = pos.z;
        }
    }
    Pos16_SnapToTerrain(out);
    return best;
}

// Path dispatcher: snap `out` onto a path point chosen by `mode`, falling back to a

// random point when the chosen helper finds none.

s32 Path_SelectPoint(struct Pos16 *out, struct Pos16 *ref, u32 mode, u32 pathId, s32 dist,
                     struct Pos16 *lo, struct Pos16 *hi)
{
    s32 rangeSquared = dist;
    s32 result = -1;
    rangeSquared *= rangeSquared;
    switch (mode) {
        case 0:
            result = Path_PickRandomPoint(out, pathId);
            break;
        case 1:
            result = Path_SnapToNearestPoint(out, ref, pathId, rangeSquared);
            break;
        case 2:
            result = Path_SnapToFarthestPoint(out, ref, pathId, rangeSquared);
            break;
        case 3:
            result = Path_FindNearestDistantPoint(out, ref, pathId, rangeSquared);
            break;
        case 4:
            result = Path_SnapToRandomFarPoint(out, ref, pathId, rangeSquared);
            break;
        case 5:
            result = Path_SnapToRandomPointInBox(out, lo, hi, pathId);
            break;
    }
    if (result < 0)
        result = Path_PickRandomPoint(out, pathId);
    return result;
}

#include "scene/terrain/terrain_sampling.h"
#include "engine/engine_globals.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "scene/terrain/terrain_probe.h"
#include "scene/collision/contact_position.h"

void ResourceRegistry_RegisterResource(u32, void *, u32);

s32 Terrain_ResetMap(void);

int abs(int);

void Terrain_Init(void)
{
    struct EngineMap *map = Heap_Alloc(sizeof(*map));
    Memory_Clear(map, sizeof(*map));
    ResourceRegistry_RegisterResource(0x56C2, map, 1);
    gTerrainMap = map;
    Terrain_ResetMap();
}

void Trap_Init(void *);

s32 Terrain_ResetMap(void)
{
    s32 i;
    struct EngineMap *map = gTerrainMap;
    if (!map)
        return 0;
    map->cells = 0;
    map->resource8 = 0;
    map->boxes = 0;
    map->routes = 0;
    map->boxList = 0;
    gTerrainTrapSerial = 0;
    map->trapCount = 0;
    for (i = 0; i < 64; i++) {
        Trap_Init(&gTerrainMap->traps[i]);
        gTerrainMap->trapTops[i] = 0;
    }
    return 1;
}

void Terrain_SetNeighborOffsets(void)
{
    struct EngineMap *map = gTerrainMap;
    struct TerrainGrid *grid = (struct TerrainGrid *)map->cells;
    map->neighborOffsets[0] = -grid->width;
    map->neighborOffsets[1] = 1;
    map->neighborOffsets[2] = grid->width;
    map->neighborOffsets[3] = -1;
}

void Terrain_BuildRowOffsets(void)
{
    s32 width = ((struct TerrainGrid *)gTerrainMap->cells)->width;
    u16 *row = gTerrainMap->rows;
    s32 offset = 0;
    s32 i = 0;
    for (; i < ((struct TerrainGrid *)gTerrainMap->cells)->height; i++) {
        row[i] = offset;
        offset += width;
    }
}

void Terrain_UpdateSize(void)
{
    gTerrainWidth = ((struct TerrainGrid *)gTerrainMap->cells)->width;
    gTerrainHeight = ((struct TerrainGrid *)gTerrainMap->cells)->height;
}

void Terrain_SetNeighborOffsets(void);

void Terrain_BuildRowOffsets(void);

void Terrain_UpdateSize(void);

u32 Terrain_LoadGridResource(u16 v)
{
    gTerrainMap->cells = ScriptProc_Start(0xAE1B, v);
    Terrain_SetNeighborOffsets();
    Terrain_BuildRowOffsets();
    Terrain_UpdateSize();
    return 0;
}

void Terrain_SetGrid(void *v)
{
    gTerrainMap->cells = v;
    Terrain_SetNeighborOffsets();
    Terrain_BuildRowOffsets();
    Terrain_UpdateSize();
}

void CellObject_Init(struct SurfaceTrack *track, struct ContactPosition *position)
{
    struct EngineMap *map = gTerrainMap;

    if (map->cells) {
        struct TerrainGrid *grid = (struct TerrainGrid *)map->cells;
        struct TerrainCell *cell;
        u32 index;
        u8 height;
        u8 shape;
        u16 flags;
        s32 x = position->x >> 8;
        s32 z = position->z >> 8;
        if (x < 0 || z < 0 || x >= gTerrainWidth || z >= gTerrainHeight)
            index = 0;
        else
            index = map->rows[z] + x;
        track->cell = index;
        track->previousCell = index;
        cell = &grid->cells[track->cell];
        height = cell->shapeAndHeight & 15;
        track->height = height;
        shape = cell->shapeAndHeight >> 4;
        track->shape = shape;
        flags = cell->flags;
        track->flags = flags;
        track->previousHeight = height;
        track->previousShape = shape;
        track->previousFlags = flags;
    }
}

s32 Terrain_GetCardinalDirectionToCell(s32 start, s32 target)
{
    s32 i, j;
    for (i = 0; i < 4; i++) {
        s32 off = gTerrainMap->neighborOffsets[i & 3];
        s32 pos = start;
        for (j = 0; j < 4; j++) {
            pos += off;
            if (pos == target)
                return (192 + i * 64) & 0xff;
        }
    }
    return -1;
}

u16 Terrain_GetHeightAt(struct ContactPosition *position)
{
    return Terrain_SampleHeight(position);
}

u16 Terrain_GetCellFlagsAt(struct ContactPosition *position)
{
    struct EngineMap *map = gTerrainMap;
    struct TerrainGrid *grid;
    struct TerrainCell *cell;
    s32 x, z, index;
    if (map->cells == NULL)
        return 0;
    grid = (struct TerrainGrid *)map->cells;
    x = position->x >> 8;
    z = position->z >> 8;
    if (x < 0 || z < 0 || x >= gTerrainWidth || z >= gTerrainHeight)
        index = 0;
    else
        index = map->rows[z] + x;
    cell = &grid->cells[index];
    return cell->flags;
}

u16 Terrain_GetHeightDifference(struct ContactPosition *a, struct ContactPosition *b)
{
    return abs(Terrain_SampleHeight(a) - Terrain_SampleHeight(b));
}

static inline void TerrainCell_MoveToPreviousRow(s32 *cellIndex)
{
    *cellIndex -= gTerrainWidth;
}

/* Check whether the two terrain cells connect along their stair axes. */

u32 Terrain_AreCellsConnected(struct ContactPosition *from, struct ContactPosition *to, u8 kind)
{
    u16 toIndex;
    u16 fromIndex;
    struct TerrainCell *toCell;
    struct TerrainCell *fromCell;
    struct TerrainCell *cell;
    u16 toFlags;
    u32 mask;
    s32 limit;
    s32 cellDelta;
    s32 neighborIndex;
    u32 fromKind;
    u32 toKind;
    u32 neighborHeight, fromHeight;
    toIndex = Terrain_GetCellIndex(to);
    toCell = (struct TerrainCell *)cellProps(toIndex);
    toFlags = toCell->flags;
    if (kind == 4) {
        mask = 2;
        limit = 0x80;
    } else {
        mask = 1;
        limit = 100;
    }
    if (toFlags & mask)
        return 0;
    if (Terrain_GetHeightDifference(from, to) > limit)
        return 0;
    fromIndex = Terrain_GetCellIndex(from);
    fromCell = (struct TerrainCell *)cellProps(fromIndex);
    fromKind = fromCell->shapeAndHeight >> 4;
    toKind = toCell->shapeAndHeight >> 4;
    cellDelta = toIndex - fromIndex;
    if (fromKind == 1) {
        u32 cellHeight, referenceHeight;
        if ((cellDelta != 1) && (cellDelta != (-1)))
            return 1;
        if ((gGameState->flags868 & 0x10) && (toFlags & 0x80))
            return 0;
        if (toKind != 0)
            return 1;
        if ((to->z & 0xFF) <= 0x7F) {
            neighborIndex = toIndex;
            TerrainCell_MoveToPreviousRow(&neighborIndex);
            cell = (struct TerrainCell *)cellProps(neighborIndex);
        } else {
            neighborIndex = toIndex + gTerrainWidth;
            cell = (struct TerrainCell *)cellProps(neighborIndex);
        }
        if (cell->shapeAndHeight >> 4)
            return 0;
        cellHeight = cell->shapeAndHeight & 15;
        referenceHeight = toCell->shapeAndHeight & 15;
        if (cellHeight != referenceHeight)
            return 0;
        if (!(cell->flags & mask))
            return 1;
        return 0;
    } else if (fromKind == 2) {
        u32 cellHeight, referenceHeight;
        if ((cellDelta != gTerrainWidth) && (cellDelta != (-gTerrainWidth)))
            return 1;
        if ((gGameState->flags868 & 0x10) && (toFlags & 0x80))
            return 0;
        if (toKind != 0)
            return 1;
        if ((to->x & 0xFF) <= 0x7F) {
            neighborIndex = toIndex - 1;
            cell = (struct TerrainCell *)cellProps(neighborIndex);
        } else {
            neighborIndex = toIndex + 1;
            cell = (struct TerrainCell *)cellProps(neighborIndex);
        }
        if (cell->shapeAndHeight >> 4)
            return 0;
        cellHeight = cell->shapeAndHeight & 15;
        referenceHeight = toCell->shapeAndHeight & 15;
        if (cellHeight != referenceHeight)
            return 0;
        if (!(cell->flags & mask))
            return 1;
        return 0;
    } else {
        neighborIndex = fromIndex;
        if ((cellDelta == gTerrainWidth) || (cellDelta == (-gTerrainWidth))) {
            if (toKind != 2)
                return 1;
            if ((to->x & 0xFF) <= 0x7F)
                neighborIndex--;
            else
                neighborIndex++;
            goto lookupNeighbor;
        } else if ((cellDelta == 1) || (cellDelta == (-1))) {
            if (toKind != 1)
                return 1;
            if ((to->z & 0xFF) <= 0x7F) {
                TerrainCell_MoveToPreviousRow(&neighborIndex);
            lookupNeighbor:
                cell = (struct TerrainCell *)cellProps(neighborIndex);
            } else {
                neighborIndex += gTerrainWidth;
                cell = (struct TerrainCell *)cellProps(neighborIndex);
            }
        } else
            return 1;
        if (cell->shapeAndHeight >> 4)
            return 0;
        neighborHeight = cell->shapeAndHeight & 15;
        fromHeight = fromCell->shapeAndHeight & 15;
        if (neighborHeight != fromHeight)
            goto blocked;
        if (!(cell->flags & mask))
            goto success;
        goto blocked;
    }
blocked:
    return 0;
success:
    return 1;
}

s32 Mod(s32, s32);

s32 Div(s32, s32);

u32 Terrain_AreCellsConnected(struct ContactPosition *from, struct ContactPosition *to, u8 kind);

static inline u32 AcceptPosition(struct ContactPosition *destination,
                                 const struct ContactPosition *candidate)
{
    *destination = *candidate;
    return 1;
}

u32 Terrain_AdjustBlockedMovement(struct SurfaceTrack *track, struct ContactPosition *from,
                                  struct ContactPosition *to, u8 kind)
{
    struct ContactPosition candidate;
    struct TerrainGrid *grid;
    u16 cell;
    s32 diff;
    if (gTerrainMap->cells == 0)
        return 0;
    grid = (struct TerrainGrid *)gTerrainMap->cells;
    {
        s32 x = to->x >> 8, z = to->z >> 8;
        s32 index;
        if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
            index = 0;
        else
            index = gTerrainMap->rows[z] + x;
        cell = index;
    }
    if ((track->cell == cell) || Terrain_AreCellsConnected(from, to, kind))
        return 0;
    diff = cell - track->cell;
    if (diff <= ((-(grid->width)) + 1)) {
        s32 delta = diff + 1;
        diff = delta + grid->width;
    } else if (diff == (-1))
        diff = 3;
    else if (diff == 1)
        diff = 4;
    else if (diff >= ((grid->width) - 1))
        diff = diff + (6 - (grid->width));
    switch ((u32)diff) {
        case 0:
            if (track->previousCell == (cell + 1)) {
                candidate = *to;
                candidate.x = (Mod(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.z = (Div(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = (Mod(track->cell, grid->width) << 8) + 1;
                to->z = (Div(track->cell, grid->width) << 8) + 1;
                break;
            } else {
                candidate = *to;
                candidate.z = (Div(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.x = (Mod(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = (Mod(track->cell, grid->width) << 8) + 1;
                to->z = (Div(track->cell, grid->width) << 8) + 1;
                break;
            }

        case 1:
            to->z = (Div(track->cell, grid->width) << 8) + 1;
            break;

        case 2:
            if (track->previousCell == (cell - 1)) {
                candidate = *to;
                candidate.x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.z = (Div(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                to->z = (Div(track->cell, grid->width) << 8) + 1;
                break;
            } else {
                candidate = *to;
                candidate.z = (Div(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                to->z = (Div(track->cell, grid->width) << 8) + 1;
                break;
            }

        case 3:
            to->x = (Mod(track->cell, grid->width) << 8) + 1;
            break;

        case 4:
            to->x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
            break;

        case 5:
            if (track->previousCell == (cell + 1)) {
                candidate = *to;
                candidate.x = (Mod(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = (Mod(track->cell, grid->width) << 8) + 1;
                to->z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                break;
            } else {
                candidate = *to;
                candidate.z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.x = (Mod(track->cell, grid->width) << 8) + 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = (Mod(track->cell, grid->width) << 8) + 1;
                to->z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                break;
            }

        case 6:
            to->z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
            break;

        case 7:
            if (track->previousCell == (cell - 1)) {
                candidate = *to;
                candidate.x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                candidate = *to;
                candidate.z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind))
                    return AcceptPosition(to, &candidate);
                to->x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                to->z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                break;
            } else {
                candidate = *to;
                candidate.z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind)) {
                    *to = candidate;
                    break;
                }
                candidate = *to;
                candidate.x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                if (Terrain_AreCellsConnected(from, &candidate, kind)) {
                    *to = candidate;
                    break;
                }
                to->x = ((Mod(track->cell, grid->width) + 1) << 8) - 1;
                to->z = ((Div(track->cell, grid->width) + 1) << 8) - 1;
                break;
            }
    }

    return 1;
}

void Terrain_SampleSurface(struct SurfaceTrack *track, struct Pos16 *out, struct Pos16 *in)
{
    if (gTerrainMap->cells) {
        u32 cell = (u16)cellIndexAt(in);
        u8 *props = cellProps(cell);
        if (track->cell != cell) {
            track->previousCell = track->cell;
            track->previousShape = track->shape;
            track->previousHeight = track->height;
            track->previousFlags = track->flags;
            track->cell = cell;
            track->shape = props[0] >> 4;
            track->height = props[0] & 0xf;
            track->flags = ((struct TerrainCell *)props)->flags;
        }
        *out = *in;
        {
            u32 sampleCell = cellIndexAt(in);
            u8 *sample = cellProps(sampleCell);
            u32 type = *sample >> 4;
            u32 height = (*sample & 0xf) << 8;
            switch (type) {
                case 1:
                    height -= (u8)in->z;
                    break;
                case 2:
                    height -= (u8)in->x;
                    break;
            }
            out->y = height;
        }
    }
}

u32 Terrain_AdjustBlockedMovement(struct SurfaceTrack *, struct ContactPosition *,
                                  struct ContactPosition *, u8);

void Terrain_SampleSurface(struct SurfaceTrack *, struct Pos16 *, struct Pos16 *);

void Terrain_MovePoint(struct SurfaceTrack *track, struct ContactPosition *position,
                       struct ContactPosition *delta, u32 unused, u32 unused2, u8 kind)
{
    struct ContactPosition target;
    target.x = position->x + delta->x;
    target.y = position->y + delta->y;
    target.z = position->z + delta->z;
    target.pad = 0x10;

    track->blocked = Terrain_AdjustBlockedMovement(track, position, &target, kind);
    Terrain_SampleSurface(track, (struct Pos16 *)position, (struct Pos16 *)&target);
}

u32 Terrain_AreCellsConnected(struct ContactPosition *, struct ContactPosition *, u8);

#define HIGH_EDGE(n) ((((n) + 1) << 8) - 1)

#define LOW_EDGE(n) (((n) << 8) + 1)

#define OFFSET(v, step, sign) ((sign) > 0 ? (v) + (step) : (v) - (step))

#define UNOFFSET(v, step, sign) ((sign) > 0 ? (v) - (step) : (v) + (step))

#define BOUND(n, sign) ((sign) > 0 ? HIGH_EDGE(n) : LOW_EDGE(n))

#define SET_FOOTPRINT_CORNER(xSign, zSign)                                                         \
    corner = destination;                                                                          \
    corner.x = OFFSET(corner.x, stepX, xSign);                                                     \
    corner.z = OFFSET(corner.z, stepZ, zSign);

#define SAMPLE_ADJUSTED_CORNER(xSign, zSign)                                                       \
    corner.x = UNOFFSET(corner.x, stepX, xSign);                                                   \
    corner.z = UNOFFSET(corner.z, stepZ, zSign);                                                   \
    Terrain_SampleSurface(track, pos, &corner);

#define TEST_FOOTPRINT_AXES(xSign, zSign)                                                          \
    probeX = *pos;                                                                                 \
    probeX.x += OFFSET(delta->x, stepX, xSign);                                                    \
    openX = Terrain_AreCellsConnected(pos, &probeX, flag);                                         \
    probeZ = *pos;                                                                                 \
    probeZ.z += OFFSET(delta->z, stepZ, zSign);                                                    \
    openZ = Terrain_AreCellsConnected(pos, &probeZ, flag);

#define SAMPLE_BLOCKED_X(xSign)                                                                    \
    Terrain_AdjustBlockedMovement(track, pos, &probeX, flag);                                      \
    probeX.x = UNOFFSET(probeX.x, stepX, xSign);                                                   \
    probeX.z += delta->z;                                                                          \
    Terrain_SampleSurface(track, pos, &probeX);

#define SAMPLE_BLOCKED_Z(zSign)                                                                    \
    Terrain_AdjustBlockedMovement(track, pos, &probeZ, flag);                                      \
    probeZ.x += delta->x;                                                                          \
    probeZ.z = UNOFFSET(probeZ.z, stepZ, zSign);                                                   \
    Terrain_SampleSurface(track, pos, &probeZ);

#define PROBE_CARDINAL(x1, z1, x2, z2)                                                             \
    {                                                                                              \
        SET_FOOTPRINT_CORNER(x1, z1);                                                              \
        if (Terrain_AdjustBlockedMovement(track, pos, &corner, flag)) {                            \
            SAMPLE_ADJUSTED_CORNER(x1, z1);                                                        \
            track->blocked = 1;                                                                    \
            return;                                                                                \
        } else {                                                                                   \
            SET_FOOTPRINT_CORNER(x2, z2);                                                          \
            if (Terrain_AdjustBlockedMovement(track, pos, &corner, flag)) {                        \
                SAMPLE_ADJUSTED_CORNER(x2, z2);                                                    \
                track->blocked = 1;                                                                \
                return;                                                                            \
            } else {                                                                               \
                Terrain_SampleSurface(track, pos, &destination);                                   \
            }                                                                                      \
        }                                                                                          \
    }

/* A blocked X axis finishes through the exit for its X direction. */

#define PROBE_DIAGONAL(xSign, zSign, finished, xBlocked)                                           \
    {                                                                                              \
        SET_FOOTPRINT_CORNER(xSign, zSign);                                                        \
        if (Terrain_AdjustBlockedMovement(track, pos, &corner, flag)) {                            \
            SAMPLE_ADJUSTED_CORNER(xSign, zSign);                                                  \
            track->blocked = 1;                                                                    \
            return;                                                                                \
        } else {                                                                                   \
            struct ContactPosition probeX, probeZ;                                                 \
            u32 openX, openZ;                                                                      \
            TEST_FOOTPRINT_AXES(xSign, zSign);                                                     \
            if (openX && openZ) {                                                                  \
                Terrain_SampleSurface(track, pos, &destination);                                   \
            } else if (!openX && !openZ) {                                                         \
                corner.x = BOUND(Mod(track->cell, gTerrainWidth), xSign);                          \
                corner.z = BOUND(Div(track->cell, gTerrainWidth), zSign);                          \
                SAMPLE_ADJUSTED_CORNER(xSign, zSign);                                              \
                goto finished;                                                                     \
            } else if (!openX) {                                                                   \
                SAMPLE_BLOCKED_X(xSign);                                                           \
                goto xBlocked;                                                                     \
            } else {                                                                               \
                SAMPLE_BLOCKED_Z(zSign);                                                           \
            finished:                                                                              \
                track->blocked = 1;                                                                \
                return;                                                                            \
            }                                                                                      \
        }                                                                                          \
    }

void Terrain_MoveFootprint(struct SurfaceTrack *track, struct ContactPosition *pos,
                           struct ContactPosition *delta, u16 stepX, u16 stepZ, u8 flag)
{
    u32 mode = 0;
    s32 tileX, tileZ, cell;
    struct ContactPosition destination, corner;
    if (delta->x > 0)
        mode = 0x10;
    else if (delta->x < 0)
        mode = 0x20;
    if (delta->z > 0)
        mode |= 1;
    else if (delta->z < 0)
        mode |= 2;
    tileX = (s8)(pos->x >> 8);
    tileZ = (s8)(pos->z >> 8);
    if (tileX < 0 || tileZ < 0 || (u32)tileX >= gTerrainWidth || (u32)tileZ >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[tileZ] + tileX;
    track->cell = cell;
    destination.x = pos->x + delta->x;
    destination.y = pos->y + delta->y;
    destination.z = pos->z + delta->z;
    destination.pad = 0x10;
    track->blocked = 0;
    switch (mode) {
        case 0:
            Terrain_SampleSurface(track, pos, &destination);
            break;
        case 0x10:
            PROBE_CARDINAL(1, 1, 1, -1);
            break;
        case 0x20:
            PROBE_CARDINAL(-1, 1, -1, -1);
            break;
        case 0x01:
            PROBE_CARDINAL(1, 1, -1, 1);
            break;
        case 0x02:
            PROBE_CARDINAL(1, -1, -1, -1);
            break;
        case 0x11:
            PROBE_DIAGONAL(1, 1, hitPosXPosZ, hitPosXNegZ);
            break;
        case 0x21:
            PROBE_DIAGONAL(-1, 1, hitNegXPosZ, hitNegXNegZ);
            break;
        case 0x12:
            PROBE_DIAGONAL(1, -1, hitPosXNegZ, hitPosXNegZ);
            break;
        case 0x22:
            PROBE_DIAGONAL(-1, -1, hitNegXNegZ, hitNegXNegZ);
            break;
    }
    return;
}

/* Cell edges a step can leave through. */
enum {
    TERRAIN_STEP_MINUS_Z = 0x1,
    TERRAIN_STEP_PLUS_Z = 0x10,
    TERRAIN_STEP_MINUS_X = 0x100,
    TERRAIN_STEP_PLUS_X = 0x1000,
};

s32 Terrain_StepTowardCellBoundary(struct ContactPosition *out, struct ContactPosition *from,
                                   struct ContactPosition *to, s32 previousStep)
{
    struct ContactPosition p;
    s32 x0, z0, x1, z1;
    s32 dx, dz;
    s32 fx, fz, rx, rz;
    u32 flags;

    dx = to->x - from->x;
    dz = to->z - from->z;
    p.y = from->y;
    fx = (u8)from->x;
    fz = (u8)from->z;
    rx = 0x100 - fx;
    rz = 0x100 - fz;
    x0 = from->x & 0xFF00;
    z0 = from->z & 0xFF00;
    x1 = x0 + 0x100;
    z1 = z0 + 0x100;
    if (to->x >= x0 && to->x <= x1 && to->z >= z0 && to->z <= z1) {
        *out = *to;
        return 1;
    }
    if (dx == 0) {
        if (dz == 0) {
            *out = *to;
            return 1;
        }
        if (dz > 0)
            p.z = z1;
        else
            p.z = z0;
        p.x = from->x;
        *out = p;
        return dz > 0 ? 2 : 3;
    }
    if (dz == 0) {
        if (dx > 0)
            p.x = x1;
        else
            p.x = x0;
        p.z = from->z;
        *out = p;
        return dx > 0 ? 5 : 4;
    }
    flags = TERRAIN_STEP_MINUS_X;
    if (dx > 0)
        flags = TERRAIN_STEP_PLUS_X;
    if (dz > 0)
        flags |= TERRAIN_STEP_PLUS_Z;
    else
        flags |= TERRAIN_STEP_MINUS_Z;
    if (flags & TERRAIN_STEP_PLUS_Z) {
        p.x = from->x + Div(rz * dx, abs(dz));
        p.z = z1;
        if (p.x >= x0 && p.x <= x1) {
            if ((p.x & 0xFF00) > (from->x & 0xFF00))
                p.x = from->x | 0xFF;
            *out = p;
            return 3;
        }
    }
    if (flags & TERRAIN_STEP_MINUS_Z) {
        p.x = from->x + Div(fz * dx, abs(dz));
        p.z = z0 - 1;
        if (p.x >= x0 && p.x <= x1) {
            if ((p.x & 0xFF00) > (from->x & 0xFF00))
                p.x = from->x | 0xFF;
            *out = p;
            return 2;
        }
    }
    if (flags & TERRAIN_STEP_MINUS_X) {
        p.x = x0 - 1;
        p.z = from->z + Div(dz * fx, abs(dx));
        if (p.z >= z0 && p.z <= z1) {
            if ((p.z & 0xFF00) > (from->z & 0xFF00))
                p.z = from->z | 0xFF;
            *out = p;
            return 4;
        }
    }
    if (flags & TERRAIN_STEP_PLUS_X) {
        p.x = x1;
        p.z = from->z + Div(dz * rx, abs(dx));
        if (p.z >= z0 && p.z <= z1) {
            if ((p.z & 0xFF00) > (from->z & 0xFF00))
                p.z = from->z | 0xFF;
            *out = p;
            return 5;
        }
    }
    return 0;
}

s32 Terrain_StepTowardCellBoundary(struct ContactPosition *out, struct ContactPosition *from,
                                   struct ContactPosition *target, s32 previousStep);

static inline u32 cellHeightAt(struct ContactPosition *pos, s32 cell)
{
    u8 *props = cellProps(cell);
    u32 type = *props >> 4;
    u32 h = (*props & 0xf) << 8;
    switch (type) {
        case 1:
            h -= (u8)pos->z;
            break;
        case 2:
            h -= (u8)pos->x;
            break;
    }
    return h;
}

// Walks up to `steps` path steps from `start`; returns 1 when the walk finishes

// (Terrain_StepTowardCellBoundary returns 1) before the terrain rises `maxRise` above start->y, else 0.

s32 Terrain_IsSegmentBelowHeightLimit(struct ContactPosition *start, struct ContactPosition *target,
                                      s32 steps, s32 maxRise)
{
    struct ContactPosition cur, next;
    s32 i, cell, stepResult;

    if (gTerrainMap->cells == NULL)
        return 0;
    stepResult = 0;
    cur = *start;
    cell = cellIndexAt((struct Pos16 *)&cur);
    for (i = 0; i < steps; i++) {
        stepResult = Terrain_StepTowardCellBoundary(&next, &cur, target, stepResult);
        if (stepResult > 1)
            cell = cellIndexAt((struct Pos16 *)&next);
        if ((s32)(cellHeightAt(&next, cell) - start->y) >= maxRise)
            return 0;
        if (stepResult == 1)
            return 1;
        cur = next;
    }
    return 0;
}

void TerrainModifiers_InitCell(struct TerrainCellOverride *override, u32 index, u32 shape,
                               u32 height, u32 attribute, u32 flags)
{
    override->index = index;
    override->flags = 0;
    override->cell.shapeAndHeight = (shape << 4) | height;
    override->cell.attribute = attribute;
    override->cell.flags = flags;
}

u8 *TerrainModifiers_FindCellOverride(s32 index, s32 mask)
{
    struct TerrainCellOverride *best;
    struct TerrainCellOverride *override = gTerrainMap->boxList;
    best = 0;
    for (; override; override = override->next) {
        if ((override->flags & mask) == 0 && override->index == index) {
            if (best == 0 ||
                (best->cell.shapeAndHeight & 0xF) < (override->cell.shapeAndHeight & 0xF))
                best = override;
        }
    }
    return (u8 *)best;
}

void TerrainModifiers_InitCell(struct TerrainCellOverride *, u32, u32, u32, u32, u32);

u32 TerrainModifiers_RegisterCell(struct TerrainCellOverride *override, u32 index, u32 shape,
                                  u32 height, u32 attribute, u32 flags)
{
    TerrainModifiers_InitCell(override, index, shape, height, attribute, flags);
    override->previous = 0;
    override->next = gTerrainMap->boxList;
    if (override->next)
        override->next->previous = override;
    gTerrainMap->boxList = override;
    return 0;
}

void TerrainModifiers_UnregisterCell(struct TerrainCellOverride *n)
{
    struct TerrainCellOverride *prev = n->previous;
    struct TerrainCellOverride *next = n->next;
    if (prev)
        prev->next = next;
    else
        gTerrainMap->boxList = next;
    if (next)
        next->previous = prev;
}

// confidence=low: tests higher adjacent cells across the selected subcell corner.

// confidence=low: compares base heights at positive subcell corners.

s32 Terrain_HasHigherCorner(struct ContactPosition *p, s32 threshold)
{
    s32 x = (p->x & 0xff00) + 128;
    s32 y = p->y & 0xff00;
    s32 z = (p->z & 0xff00) + 128;
    s32 index = cellIndexAt((struct Pos16 *)p);
    u8 *data = cellProps(index);
    s32 height;
    struct TerrainSignedProbe sample;
    u32 low;
    if (!data)
        return 0;
    height = *data & 15;
    low = 255;
    if ((u8)p->x < threshold) {
        low &= (u16)p->z;
        if ((s32)low < threshold)
            return 0;
        sample.x = x;
        sample.y = y;
        sample.z = z + 255;
        data = cellProps(cellIndexAt((struct Pos16 *)&sample));
    } else {
        low &= (u16)p->z;
        if ((s32)low >= threshold) {
            sample.x = x + 255;
            sample.y = y;
            sample.z = z;
            data = cellProps(cellIndexAt((struct Pos16 *)&sample));
            if (height < (*data & 15))
                return 1;
            sample.x = x;
            sample.y = y;
            sample.z = z + 255;
            data = cellProps(cellIndexAt((struct Pos16 *)&sample));
            if (height < (*data & 15))
                return 1;
            sample.x = x + 255;
            sample.y = y;
            sample.z = z + 255;
            data = cellProps(cellIndexAt((struct Pos16 *)&sample));
        } else {
            sample.x = x + 255;
            sample.y = y;
            sample.z = z;
            data = cellProps(cellIndexAt((struct Pos16 *)&sample));
        }
    }
    if (height >= (*data & 15))
        return 0;
    return 1;
}

// confidence=low: returns higher-cell flags used by SceneIndicator_CreateFromScript.

u32 Terrain_GetHigherNeighborMask(struct ContactPosition *p)
{
    struct TerrainProbe center, sample;
    u32 result = 0;
    u32 height;
    center.x = (p->x & ~255) | 128;
    center.y = p->y & ~255;
    center.z = (p->z & ~255) + 128;
    height = *cellProps(Terrain_GetCellIndex((struct ContactPosition *)&center)) & 15;
    sample.x = center.x - 256;
    sample.y = center.y;
    sample.z = center.z + 256;
    if ((*cellProps(Terrain_GetCellIndex((struct ContactPosition *)&sample)) & 15u) > height)
        result |= 1;
    sample.x = center.x;
    sample.y = center.y;
    sample.z = center.z + 256;
    if ((*cellProps(Terrain_GetCellIndex((struct ContactPosition *)&sample)) & 15u) > height)
        result |= 2;
    sample.x = center.x + 256;
    sample.y = center.y;
    sample.z = center.z + 256;
    if ((*cellProps(Terrain_GetCellIndex((struct ContactPosition *)&sample)) & 15u) > height)
        result |= 4;
    sample.x = center.x + 256;
    sample.y = center.y;
    sample.z = center.z;
    if ((*cellProps(Terrain_GetCellIndex((struct ContactPosition *)&sample)) & 15u) > height)
        result |= 8;
    sample.x = center.x + 256;
    sample.y = center.y;
    sample.z = center.z - 256;
    if ((*cellProps(Terrain_GetCellIndex((struct ContactPosition *)&sample)) & 15u) > height)
        result |= 16;
    return result;
}

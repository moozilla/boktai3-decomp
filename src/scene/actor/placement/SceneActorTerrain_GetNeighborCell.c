#include "scene/motion/scene_actor_terrain.h"
s32 SceneActorTerrain_GetNeighborCell(struct SceneActorTerrainView *actor, s32 direction)
{
    struct ContactPosition center;
    s32 nextCell;
    s32 nextKind;
    s32 currentKind;
    u32 nextFlags;
    s32 nextHeight, currentHeight, difference, layerDelta;
    switch (direction) {
        case 0:
            nextCell = actor->terrainCell + 1;
            break;
        case 1: {
            u16 *current = &actor->terrainCell;
            nextCell = SceneActorTerrain_Width() + *current;
            break;
        }
        case 2:
            nextCell = actor->terrainCell - 1;
            break;
        case 3: {
            u32 cellValue = actor->terrainCell;
            nextCell = cellValue - SceneActorTerrain_Width();
            break;
        }
        default:
            nextCell = actor->terrainCell;
            break;
    }
    nextKind = SceneActorTerrain_GetCell(nextCell)->shapeAndHeight >> 4;
    currentKind = SceneActorTerrain_GetCell(actor->terrainCell)->shapeAndHeight >> 4;
    nextFlags = SceneActorTerrain_GetCell(nextCell)->flags;
    SceneActorTerrain_GetCenter(nextCell, &center);
    nextHeight = SceneActorTerrain_GetHeight(nextCell, &center);
    SceneActorTerrain_GetCenter(actor->terrainCell, &center);
    currentHeight = SceneActorTerrain_GetHeight(actor->terrainCell, &center);
    difference = nextHeight - currentHeight;
    layerDelta = (((currentHeight + 255) >> 8) - ((nextHeight + 255) >> 8)) * 256;
    if (nextFlags & 0x43)
        return -1;
    if (!difference)
        return nextCell;
    if (nextKind == 1) {
        if (direction == 1) {
            if (currentKind == 1) {
                if (layerDelta != 256)
                    return -1;
            } else if (layerDelta != 0)
                return -1;
        } else if (direction == 3) {
            // concession-ok(duplicate-branches): the ROM keeps this kind of test with two identical arms at 08076BE0 and 08076C0E; the authors spelled out every kind pairing, with slope values that coincide
            if (currentKind == 1) {
                if (layerDelta != -256)
                    return -1;
            } else {
                if (layerDelta != -256)
                    return -1;
            }
        } else
            return -1;
    } else if (nextKind == 2) {
        if (direction == 0) {
            if (currentKind == 2) {
                if (layerDelta != 256)
                    return -1;
            } else if (layerDelta != 0)
                return -1;
        } else if (direction == 2) {
            // concession-ok(duplicate-branches): the ROM keeps this kind of test with two identical arms at 08076BE0 and 08076C0E; the authors spelled out every kind pairing, with slope values that coincide
            if (currentKind == 2) {
                if (layerDelta != -256)
                    return -1;
            } else {
                if (layerDelta != -256)
                    return -1;
            }
        } else
            return -1;
    }
    if (currentKind == 1) {
        if (direction == 1) {
            // concession-ok(duplicate-branches): the ROM keeps this kind of test with two identical arms at 08076BE0 and 08076C0E; the authors spelled out every kind pairing, with slope values that coincide
            if (nextKind == 1) {
                if (layerDelta != 256)
                    return -1;
            } else {
                if (layerDelta != 256)
                    return -1;
            }
        } else if (direction == 3) {
            if (nextKind == 1) {
                if (layerDelta != -256)
                    return -1;
            } else if (layerDelta != 0)
                return -1;
        } else
            return -1;
    } else if (currentKind == 2) {
        if (direction == 0) {
            // concession-ok(duplicate-branches): the ROM keeps this kind of test with two identical arms at 08076BE0 and 08076C0E; the authors spelled out every kind pairing, with slope values that coincide
            if (nextKind == 2) {
                if (layerDelta != 256)
                    return -1;
            } else {
                if (layerDelta != 256)
                    return -1;
            }
        } else if (direction == 2) {
            if (nextKind == 2) {
                if (layerDelta != -256)
                    return -1;
            } else if (layerDelta != 0)
                return -1;
        } else
            return -1;
    }
    if ((currentKind == 2 && nextKind == 2) || (currentKind == 1 && nextKind == 1)) {
        if (abs(difference) > 256)
            return -1;
    } else if (abs(difference) > 255)
        return -1;
    return nextCell;
}

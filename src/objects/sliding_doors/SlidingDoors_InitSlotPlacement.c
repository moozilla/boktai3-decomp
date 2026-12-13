#include "objects/sliding_doors/scene_object_controller.h"
#include "scene/motion/scene_actor_terrain.h"
void TerrainModifiers_RegisterCell(void *, u32, u32, u32, u32, u32);
void SlidingDoors_UpdateIdleA(void);
void SlidingDoors_UpdateIdleB(void);

// confidence=low: places a newly appended scene object on its terrain cell and starts its idle state.
void SlidingDoors_InitSlotPlacement(struct SceneObjPool *mgr, struct SceneObjSlot *obj)
{
    s32 cell = cellIndexAt(&obj->pos.position);
    struct DisplaySequenceSprite *sprite;
    switch (obj->dir) {
        case 0:
            obj->cellA = cell - 1;
            obj->cellB = cell;
            obj->pos.position.z += 0x80;
            break;
        case 1:
            obj->cellA = cell - ((struct TerrainGrid *)gTerrainMap->cells)->width;
            obj->cellB = cell;
            obj->pos.position.x += 0x80;
            break;
        case 2:
            obj->cellA = cell;
            obj->cellB = cell - 1;
            obj->pos.position.z += 0x80;
            break;
        case 3:
            obj->cellA = cell;
            obj->cellB = cell - ((struct TerrainGrid *)gTerrainMap->cells)->width;
            obj->pos.position.x += 0x80;
            break;
    }
    obj->cellHeight = SceneActorTerrain_GetCell(obj->cellA)->shapeAndHeight & 15;
    TerrainModifiers_RegisterCell(obj->terrain, obj->cellA, 0, obj->cellHeight, 0xff, 0);
    sprite = &obj->sprite;
    if (mgr->separatePalettes == 0) {
        switch (obj->type) {
            case 2:
                AnimData_SelectPaletteBank(&mgr->animationData[2][obj->animationIndex], 0xe6);
                Sprite_Init(sprite, &mgr->animationData[2][obj->animationIndex], 0);
                break;
            case 16:
                Sprite_Init(sprite, &mgr->animationData[3][obj->animationIndex], 0);
                break;
        }
    } else {
        switch (obj->paletteBank) {
            case 0:
                AnimData_SelectPaletteBank(&mgr->animationData[2][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->animationData[2][obj->animationIndex], 0);
                break;
            case 1:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[0][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[0][obj->animationIndex], 0);
                break;
            case 2:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[1][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[1][obj->animationIndex], 0);
                break;
            case 3:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[2][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[2][obj->animationIndex], 0);
                break;
            case 4:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[3][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[3][obj->animationIndex], 0);
                break;
            case 5:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[4][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[4][obj->animationIndex], 0);
                break;
            case 6:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[5][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[5][obj->animationIndex], 0);
                break;
            case 7:
                AnimData_SelectPaletteBank(&mgr->paletteAnimationData[6][obj->animationIndex],
                                           obj->paletteBank + 0xe6);
                Sprite_Init(sprite, &mgr->paletteAnimationData[6][obj->animationIndex], 0);
                break;
        }
    }
    sprite->position = obj->r0.signedPosition;
    if (!(obj->dir & 1)) {
        sprite->position.x -= 0x20;
        sprite->position.z += 0x20;
    } else {
        sprite->position.x += 0x20;
        sprite->position.z -= 0x20;
        sprite->flags |= 4;
    }
    obj->q0.signedPosition = sprite->position;
    if (obj->variant == 0) {
        obj->callback = SlidingDoors_UpdateIdleA;
        SceneObjSlot_ResetPose(obj, 0);
    } else if (obj->variant == 1) {
        obj->callback = SlidingDoors_UpdateIdleB;
        SceneObjSlot_ResetPose(obj, 2);
    } else {
        obj->callback = SlidingDoors_UpdateIdleA;
        SceneObjSlot_ResetPose(obj, 0);
    }
    if (obj->variant == 0) {
        obj->terrain->cell.flags &= ~2;
        obj->terrain->cell.flags |= 3;
        obj->terrain->cell.shapeAndHeight =
            (obj->terrain->cell.shapeAndHeight & 0xf0) | (obj->cellHeight + 1);
    } else if (obj->variant == 1) {
        obj->terrain->cell.flags &= ~3;
        obj->terrain->cell.flags |= 2;
        obj->terrain->cell.shapeAndHeight =
            (obj->terrain->cell.shapeAndHeight & 0xf0) | obj->cellHeight;
    }
}

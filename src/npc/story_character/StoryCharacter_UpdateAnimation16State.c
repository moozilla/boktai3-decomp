#include "scene/motion/scene_actor_terrain.h"
#include "scene/motion/scene_actor_chase_types.h"
#include "npc/manager/scene_actor_lifecycle.h"

static inline s32 GetGroundHeight(const struct ContactPosition *pos)
{
    s32 cell = SceneActorTerrain_GetCellIndex(pos);
    struct SceneActorChaseTerrainOverride *override =
        (void *)TerrainModifiers_FindCellOverride(cell, 1);
    struct SceneActorChaseTerrainCell *tile =
        override ? &override->properties
                 : &((struct SceneActorChaseTerrainGrid *)gTerrainMap->cells)->cells[cell];
    s32 stairs = tile->attributes >> 4;
    s32 height = (tile->attributes & 15) << 8;
    switch (stairs) {
        case 1:
            height -= pos->z & 255;
            break;
        case 2:
            height -= pos->x & 255;
            break;
    }
    return height;
}

void StoryCharacter_UpdateAnimation16State(void *context, struct SceneActor *p)
{
    s32 height;
    u32 r;
    u16 mask;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case 27:
                r = 0x10;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 28:
            case 29:
            default:
                r = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, r, 1, 0, 4);
        mask = 0x80 << 1;
        p->flags |= mask;
    }
    {
        u16 mask = 0x80 << 3;
        p->flags |= mask;
    }

    height = GetGroundHeight(&p->body.position);
    if (p->body.position.y <= height) {
        p->body.position.y = height;
        p->finished = 1;
    } else {
        p->body.motion.y = -p->speed;
    }
}

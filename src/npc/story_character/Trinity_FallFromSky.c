#include "npc/story_character/scene_character.h"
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

void Trinity_FallFromSky(void *context, struct SceneActor *p)
{
    s32 height;
    u32 entry;
    u16 mask;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                entry = 0x10;
                break;
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
            case SCENE_CHARACTER_ZAZIE:
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
            case SCENE_CHARACTER_LADY:
            case SCENE_CHARACTER_CARMILLA:
            case SCENE_CHARACTER_CARMILLA_MEMORY:
            case SCENE_CHARACTER_OLD_MAN:
            case SCENE_CHARACTER_OLD_WOMAN:
            case SCENE_CHARACTER_OLDER_GIRL:
            case SCENE_CHARACTER_UNPLACED_E2FE:
            case SCENE_CHARACTER_SMITH:
            case SCENE_CHARACTER_MARCELLO:
            case SCENE_CHARACTER_UNPLACED_DFCE:
            case SCENE_CHARACTER_YOUNG_MAN:
            case SCENE_CHARACTER_VIOLET:
            case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
            case SCENE_CHARACTER_UNPLACED_DFFE:
            case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
            case SCENE_CHARACTER_UNPLACED_E03E:
            case SCENE_CHARACTER_COACH:
            case SCENE_CHARACTER_ENNIO:
            case SCENE_CHARACTER_LUIS:
            case SCENE_CHARACTER_TRINITY_BOUND:
            case SCENE_CHARACTER_PHANTOM_SABATA:
            default:
                entry = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, entry, 1, 0, 4);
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

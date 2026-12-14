#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
#include "scene/motion/scene_actor_terrain.h"
// confidence=low: state actor kind 28 dash with decreasing speed and height above terrain.
static inline s32 trunc12(s32 x)
{
    return x >= 0 ? x >> 12 : -((-x) >> 12);
}
static inline void polar(struct ContactPosition *v, u32 angle, s32 speed)
{
    s32 x = trunc12(gSineTable[(angle + 64) & 255] * speed);
    v->x = x;
    v->y = 0;
    v->z = trunc12(gSineTable[angle] * speed);
}
void TrinityBound_DropToGround(void *ctx, struct SceneActor *npc, s32 tick)
{
    struct SceneCharacterTrinityWork *trinity = &npc->work.trinity;
    if (npc->animationEntered) {
        u32 anim;
        npc->animationEntered = 0;
        npc->finished = 0;
        switch (npc->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                anim = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                anim = 0;
                break;
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                anim = 0;
                break;
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                anim = 0;
                break;
            case SCENE_CHARACTER_LADY:
                anim = 0;
                break;
            case SCENE_CHARACTER_CARMILLA:
                anim = 0;
                break;
            case SCENE_CHARACTER_CARMILLA_MEMORY:
                anim = 0;
                break;
            case SCENE_CHARACTER_OLD_MAN:
                anim = 0;
                break;
            case SCENE_CHARACTER_OLD_WOMAN:
                anim = 0;
                break;
            case SCENE_CHARACTER_OLDER_GIRL:
                anim = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E2FE:
                anim = 0;
                break;
            case SCENE_CHARACTER_SMITH:
                anim = 0;
                break;
            case SCENE_CHARACTER_MARCELLO:
                anim = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFCE:
                anim = 0;
                break;
            case SCENE_CHARACTER_YOUNG_MAN:
                anim = 0;
                break;
            case SCENE_CHARACTER_VIOLET:
                anim = 0;
                break;
            case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                anim = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFFE:
                anim = 0;
                break;
            case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                anim = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E03E:
                anim = 0;
                break;
            case SCENE_CHARACTER_COACH:
                anim = 0;
                break;
            case SCENE_CHARACTER_ENNIO:
                anim = 0;
                break;
            case SCENE_CHARACTER_LUIS:
                anim = 0;
                break;
            case SCENE_CHARACTER_TRINITY:
                anim = 0;
                break;
            case SCENE_CHARACTER_TRINITY_BOUND:
                anim = 7;
                break;
            case SCENE_CHARACTER_PHANTOM_SABATA:
                anim = 0;
                break;
            default:
                anim = 0;
                break;
        }
        Actor_PlayAnimationEntry(npc, anim, 1, 0, 4);
        trinity->dropHeight = 300;
        npc->animationPhase = 0;
    }
    SceneActor_SetFlags(npc, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    switch (npc->animationPhase) {
        case 0:
            if (tick > 3) {
                npc->animationPhase = 1;
                npc->stateFrame = 0;
            }
            break;
        case 1: {
            struct ContactPosition *pos;
            polar(&npc->body.motion, npc->targetAngle, npc->speed);
            pos = &npc->body.position;
            npc->body.position.y =
                trinity->dropHeight + SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(pos), pos);
            npc->speed = (u32)npc->speed * 3 >> 2;
            if (tick > 3) {
                if (trinity->dropHeight >= (tick << 3))
                    trinity->dropHeight -= tick << 3;
                else
                    trinity->dropHeight = 0;
            }
            if ((u32)npc->speed <= 19 && trinity->dropHeight == 0) {
                Sound_PlaySong(680);
                npc->animationPhase++;
            }
        } break;
        case 2:
            npc->finished = 1;
            break;
    }
}

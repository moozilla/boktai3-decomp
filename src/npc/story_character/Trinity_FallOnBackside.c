#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
extern s16 gSineTable[];
static inline s32 shift12(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
void Trinity_FallOnBackside(void *context, struct SceneActor *p)
{
    u32 entry;
    struct ContactPosition *vel;
    u8 angle;
    u32 spd;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                entry = 13;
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
        Actor_PlayAnimationEntry(p, entry, 1, 1, 4);
    }

    if (p->speed == 0) {
        p->finished = 1;
        return;
    }
    vel = &p->body.motion;
    angle = p->targetAngle;
    spd = p->speed;
    vel->x = shift12(spd * gSineTable[(angle + 0x40) & 0xff]);
    vel->y = 0;
    vel->z = shift12(spd * gSineTable[angle]);
    p->speed = (u32)p->speed * 3 / 4;
}

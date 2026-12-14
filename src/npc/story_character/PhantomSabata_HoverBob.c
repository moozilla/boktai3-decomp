#include "npc/story_character/scene_character.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/math/math_shift.h"
#include "npc/manager/scene_actor_lifecycle.h"

extern s16 gSineTable[];

void PhantomSabata_HoverBob(u32 context, struct SceneActor *p, u32 ticks)
{
    u32 animation;
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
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
                animation = 0;
                break;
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
            case SCENE_CHARACTER_TRINITY:
            case SCENE_CHARACTER_TRINITY_BOUND:
                animation = 0;
                break;
            case SCENE_CHARACTER_PHANTOM_SABATA:
                animation = 0xb;
                break;
            default:
                animation = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, animation, 1, 0, 4);
        CpuSet(gPaletteBankData + 0x5C0, (u8 *)p + 0x1CC, 0x04000008);
    }
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    ((struct ContactPosition *)p->drawable.sequence.position)->y +=
        0x80 + (Math_ShiftTowardZero(gSineTable[(ticks << 2) & 0xFF] << 4, 12));
    if (ticks & 0x10)
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_HIDDEN);
}

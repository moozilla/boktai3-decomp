#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
void DisplayAnimation_SetFlags(void *, u32);
void DisplayAnimation_ClearFlags(void *, u32);
s32 DisplayAnimation_SetPalette(void *, u32, u32, u32);
void Sound_PlaySong(u32);
s32 __divsi3(s32, s32);
void SunOrb_BeginSlotContraction(s32);
static inline s32 Interpolate(s32 start, s32 end, s32 tick, s32 duration)
{
    s32 delta;
    if (tick <= 0)
        return start;
    if (tick >= duration)
        return end;
    delta = __divsi3((s32)((u32)(end - start) << 8) * tick, duration);
    if (delta >= 0)
        delta >>= 8;
    else
        delta = -(-delta >> 8);
    return start + delta;
}
void Trinity_AscendInLight(void *context, struct SceneActor *p, s32 a2)
{
    struct SceneCharacterTrinityWork *trinity = &p->work.trinity;
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    if (p->animationEntered) {
        u32 animId;
        p->animationEntered = 0;
        p->finished = 0;
        DisplayAnimation_SetFlags(&p->drawable.common, 2);
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                animId = 0x10;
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
            case SCENE_CHARACTER_COACH:
            case SCENE_CHARACTER_ENNIO:
            case SCENE_CHARACTER_LUIS:
            case SCENE_CHARACTER_TRINITY_BOUND:
            case SCENE_CHARACTER_PHANTOM_SABATA:
            default:
                animId = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, animId, 1, 1, 4);
        p->animationPhase = 0;
        p->stateFrame = 0;
        a2 = 0;
        Sound_PlaySong(0x577);
    }
    switch (p->animationPhase) {
        case 0:
            if (a2 <= 119) {
                s32 color = Interpolate(0x40, 0, a2, 0x78);
                DisplayAnimation_SetPalette(&p->drawable.common, color, color, 0);
                p->body.position.y = Interpolate(p->target.y, p->target.y + 0x40, a2, 0x78);
            } else {
                DisplayAnimation_SetPalette(&p->drawable.common, 0x40, 0x40, 0);
                DisplayAnimation_ClearFlags(&p->drawable.common, 2);
                SunOrb_BeginSlotContraction(trinity->orb);
                p->animationPhase++;
                SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_HIDDEN);
            }
            break;
        case 1:
            SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_HIDDEN);
            p->finished = 1;
            break;
    }
}

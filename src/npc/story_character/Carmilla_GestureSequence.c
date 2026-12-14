#include "npc/story_character/scene_character.h"
#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"

void Carmilla_GestureSequence(u32 ctx, struct SceneActor *p)
{
    u32 entry;
    s32 phase;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_CARMILLA:
                entry = 6;
                break;
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
            case SCENE_CHARACTER_ZAZIE:
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
            case SCENE_CHARACTER_LADY:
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
            case SCENE_CHARACTER_TRINITY:
            case SCENE_CHARACTER_TRINITY_BOUND:
            case SCENE_CHARACTER_PHANTOM_SABATA:
            default:
                entry = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, entry, 2, 1, 4);
        p->animationPhase = 0;
    }

    phase = p->animationPhase;
    if (phase == 1)
        goto phase1;
    if (phase > 1)
        return;
    if (phase)
        return;
    if (!DisplayAnimation_TestFinished(&p->drawable.common))
        return;
    switch (p->kind) {
        case SCENE_CHARACTER_CARMILLA:
            entry = 5;
            break;
        case SCENE_CHARACTER_ITEM_SHOP_CLERK:
        case SCENE_CHARACTER_ZAZIE:
        case SCENE_CHARACTER_SWORD_SHOP_CLERK:
        case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
        case SCENE_CHARACTER_LADY:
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
        case SCENE_CHARACTER_TRINITY:
        case SCENE_CHARACTER_TRINITY_BOUND:
        case SCENE_CHARACTER_PHANTOM_SABATA:
        default:
            entry = 0;
            break;
    }
    Actor_PlayAnimationEntry(p, entry, 1, 1, 4);
    p->animationPhase = 1;
    return;
phase1:
    if (!DisplayAnimation_TestFinished(&p->drawable.common))
        return;
    p->finished = phase;
    p->animationPhase = 2;
}

#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void TrinityBound_RunSequence(void *context, struct SceneActor *p, s32 a2)
{
    if (p->animationEntered) {
        s32 animId;
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                animId = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                animId = 0;
                break;
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                animId = 0;
                break;
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                animId = 0;
                break;
            case SCENE_CHARACTER_LADY:
                animId = 0;
                break;
            case SCENE_CHARACTER_CARMILLA:
                animId = 0;
                break;
            case SCENE_CHARACTER_CARMILLA_MEMORY:
                animId = 0;
                break;
            case SCENE_CHARACTER_OLD_MAN:
                animId = 0;
                break;
            case SCENE_CHARACTER_OLD_WOMAN:
                animId = 0;
                break;
            case SCENE_CHARACTER_OLDER_GIRL:
                animId = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E2FE:
                animId = 0;
                break;
            case SCENE_CHARACTER_SMITH:
                animId = 0;
                break;
            case SCENE_CHARACTER_MARCELLO:
                animId = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFCE:
                animId = 0;
                break;
            case SCENE_CHARACTER_YOUNG_MAN:
                animId = 0;
                break;
            case SCENE_CHARACTER_VIOLET:
                animId = 0;
                break;
            case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                animId = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFFE:
                animId = 0;
                break;
            case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                animId = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E03E:
                animId = 0;
                break;
            case SCENE_CHARACTER_COACH:
                animId = 0;
                break;
            case SCENE_CHARACTER_ENNIO:
                animId = 0;
                break;
            case SCENE_CHARACTER_LUIS:
                animId = 0;
                break;
            case SCENE_CHARACTER_TRINITY:
                animId = 0;
                break;
            case SCENE_CHARACTER_TRINITY_BOUND:
                animId = 5;
                break;
            case SCENE_CHARACTER_PHANTOM_SABATA:
                animId = 0;
                break;
            default:
                animId = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, animId, 2, 0, 4);
        p->animationPhase = 0;
        p->stateFrame = 0;
    }
    switch (p->animationPhase) {
        case 0:
            if (DisplayAnimation_TestFinished(&p->drawable.common)) {
                s32 animId;
                switch (p->kind) {
                    case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ZAZIE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_LADY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_CARMILLA:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_CARMILLA_MEMORY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLD_MAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLD_WOMAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLDER_GIRL:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_E2FE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_SMITH:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_MARCELLO:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_DFCE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_YOUNG_MAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_VIOLET:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_DFFE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_E03E:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_COACH:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ENNIO:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_LUIS:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_TRINITY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_TRINITY_BOUND:
                        animId = 6;
                        break;
                    case SCENE_CHARACTER_PHANTOM_SABATA:
                        animId = 0;
                        break;
                    default:
                        animId = 0;
                        break;
                }
                Actor_PlayAnimationEntry(p, animId, 2, 0, 4);
                p->animationPhase++;
                p->stateFrame = 0;
            }
            break;
        case 1:
            if (a2 > 0xa) {
                s32 animId;
                switch (p->kind) {
                    case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ZAZIE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_LADY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_CARMILLA:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_CARMILLA_MEMORY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLD_MAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLD_WOMAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_OLDER_GIRL:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_E2FE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_SMITH:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_MARCELLO:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_DFCE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_YOUNG_MAN:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_VIOLET:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_DFFE:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_UNPLACED_E03E:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_COACH:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_ENNIO:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_LUIS:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_TRINITY:
                        animId = 0;
                        break;
                    case SCENE_CHARACTER_TRINITY_BOUND:
                        animId = 5;
                        break;
                    case SCENE_CHARACTER_PHANTOM_SABATA:
                        animId = 0;
                        break;
                    default:
                        animId = 0;
                        break;
                }
                Actor_PlayAnimationEntry(p, animId, 2, 0, 4);
                p->animationPhase++;
            }
            break;
        case 2:
            if (DisplayAnimation_TestFinished(&p->drawable.common)) {
                p->finished = 1;
            }
            break;
    }
}

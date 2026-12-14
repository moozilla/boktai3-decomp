#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void SceneCharacter_UpdateAnimationSevenSixFive(void *unused, struct SceneActor *p)
{
    if (p->animationEntered) {
        s32 entry;
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_SMITH:
                entry = 7;
                break;
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
            case SCENE_CHARACTER_ZAZIE:
            case SCENE_CHARACTER_LADY:
            case SCENE_CHARACTER_CARMILLA:
            case SCENE_CHARACTER_CARMILLA_MEMORY:
            case SCENE_CHARACTER_OLD_MAN:
            case SCENE_CHARACTER_OLD_WOMAN:
            case SCENE_CHARACTER_OLDER_GIRL:
            case SCENE_CHARACTER_UNPLACED_E2FE:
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
        Actor_PlayAnimationEntry(p, entry, 2, 0, 4);
        p->animationPhase = 0;
    }
    if (DisplayAnimation_TestFinished(&p->drawable.common)) {
        switch (p->animationPhase) {
            case 0: {
                s32 entry;
                switch (p->kind) {
                    case SCENE_CHARACTER_SMITH:
                        entry = 6;
                        break;
                    case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                    case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                    case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                    case SCENE_CHARACTER_ZAZIE:
                    case SCENE_CHARACTER_LADY:
                    case SCENE_CHARACTER_CARMILLA:
                    case SCENE_CHARACTER_CARMILLA_MEMORY:
                    case SCENE_CHARACTER_OLD_MAN:
                    case SCENE_CHARACTER_OLD_WOMAN:
                    case SCENE_CHARACTER_OLDER_GIRL:
                    case SCENE_CHARACTER_UNPLACED_E2FE:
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
                Actor_PlayAnimationEntry(p, entry, 2, 0, 4);
                p->animationPhase++;
                break;
            }
            case 1: {
                s32 entry;
                switch (p->kind) {
                    case SCENE_CHARACTER_SMITH:
                        entry = 5;
                        break;
                    case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                    case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                    case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                    case SCENE_CHARACTER_ZAZIE:
                    case SCENE_CHARACTER_LADY:
                    case SCENE_CHARACTER_CARMILLA:
                    case SCENE_CHARACTER_CARMILLA_MEMORY:
                    case SCENE_CHARACTER_OLD_MAN:
                    case SCENE_CHARACTER_OLD_WOMAN:
                    case SCENE_CHARACTER_OLDER_GIRL:
                    case SCENE_CHARACTER_UNPLACED_E2FE:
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
                Actor_PlayAnimationEntry(p, entry, 2, 0, 4);
                p->animationPhase++;
                break;
            }
            case 2:
                p->finished = 1;
                p->animationPhase++;
                break;
            default:
                return;
        }
    }
}

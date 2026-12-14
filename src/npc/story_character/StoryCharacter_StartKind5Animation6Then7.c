#include "npc/story_character/scene_character.h"
#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"

void StoryCharacter_StartKind5Animation6Then7(u32 ctx, struct SceneActor *p)
{
    u32 r;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                r = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                r = 6;
                break;
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                r = 0;
                break;
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                r = 0;
                break;
            case SCENE_CHARACTER_LADY:
                r = 0;
                break;
            case SCENE_CHARACTER_CARMILLA:
                r = 0;
                break;
            case SCENE_CHARACTER_CARMILLA_MEMORY:
                r = 0;
                break;
            case SCENE_CHARACTER_OLD_MAN:
                r = 0;
                break;
            case SCENE_CHARACTER_OLD_WOMAN:
                r = 0;
                break;
            case SCENE_CHARACTER_OLDER_GIRL:
                r = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E2FE:
                r = 0;
                break;
            case SCENE_CHARACTER_SMITH:
                r = 0;
                break;
            case SCENE_CHARACTER_MARCELLO:
                r = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFCE:
                r = 0;
                break;
            case SCENE_CHARACTER_YOUNG_MAN:
                r = 0;
                break;
            case SCENE_CHARACTER_VIOLET:
                r = 0;
                break;
            case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                r = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFFE:
                r = 0;
                break;
            case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                r = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E03E:
                r = 0;
                break;
            case SCENE_CHARACTER_COACH:
                r = 0;
                break;
            case SCENE_CHARACTER_ENNIO:
                r = 0;
                break;
            case SCENE_CHARACTER_LUIS:
                r = 0;
                break;
            case SCENE_CHARACTER_TRINITY:
                r = 0;
                break;
            case SCENE_CHARACTER_TRINITY_BOUND:
                r = 0;
                break;
            case SCENE_CHARACTER_PHANTOM_SABATA:
                r = 0;
                break;
            default:
                r = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, r, 2, 1, 4);
        p->animationPhase = 0;
    }

    switch (p->animationPhase) {
        case 0:
            if (!DisplayAnimation_TestFinished(&p->drawable.common))
                break;
            switch (p->kind) {
                case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                    r = 0;
                    break;
                case SCENE_CHARACTER_ZAZIE:
                    r = 7;
                    break;
                case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                    r = 0;
                    break;
                case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                    r = 0;
                    break;
                case SCENE_CHARACTER_LADY:
                    r = 0;
                    break;
                case SCENE_CHARACTER_CARMILLA:
                    r = 0;
                    break;
                case SCENE_CHARACTER_CARMILLA_MEMORY:
                    r = 0;
                    break;
                case SCENE_CHARACTER_OLD_MAN:
                    r = 0;
                    break;
                case SCENE_CHARACTER_OLD_WOMAN:
                    r = 0;
                    break;
                case SCENE_CHARACTER_OLDER_GIRL:
                    r = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_E2FE:
                    r = 0;
                    break;
                case SCENE_CHARACTER_SMITH:
                    r = 0;
                    break;
                case SCENE_CHARACTER_MARCELLO:
                    r = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_DFCE:
                    r = 0;
                    break;
                case SCENE_CHARACTER_YOUNG_MAN:
                    r = 0;
                    break;
                case SCENE_CHARACTER_VIOLET:
                    r = 0;
                    break;
                case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                    r = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_DFFE:
                    r = 0;
                    break;
                case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                    r = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_E03E:
                    r = 0;
                    break;
                case SCENE_CHARACTER_COACH:
                    r = 0;
                    break;
                case SCENE_CHARACTER_ENNIO:
                    r = 0;
                    break;
                case SCENE_CHARACTER_LUIS:
                    r = 0;
                    break;
                case SCENE_CHARACTER_TRINITY:
                    r = 0;
                    break;
                case SCENE_CHARACTER_TRINITY_BOUND:
                    r = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    r = 0;
                    break;
                default:
                    r = 0;
                    break;
            }
            Actor_PlayAnimationEntry(p, r, 1, 1, 4);
            p->animationPhase++;
            break;
        case 1:
            p->finished = p->animationPhase;
            break;
        default:
            break;
    }
}

#include "npc/story_character/scene_character.h"
#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"

void StoryCharacter_StartKind5Animation6Then7(u32 ctx, struct SceneActor *p)
{
    u32 entry;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                entry = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                entry = 6;
                break;
            case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                entry = 0;
                break;
            case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                entry = 0;
                break;
            case SCENE_CHARACTER_LADY:
                entry = 0;
                break;
            case SCENE_CHARACTER_CARMILLA:
                entry = 0;
                break;
            case SCENE_CHARACTER_CARMILLA_MEMORY:
                entry = 0;
                break;
            case SCENE_CHARACTER_OLD_MAN:
                entry = 0;
                break;
            case SCENE_CHARACTER_OLD_WOMAN:
                entry = 0;
                break;
            case SCENE_CHARACTER_OLDER_GIRL:
                entry = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E2FE:
                entry = 0;
                break;
            case SCENE_CHARACTER_SMITH:
                entry = 0;
                break;
            case SCENE_CHARACTER_MARCELLO:
                entry = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFCE:
                entry = 0;
                break;
            case SCENE_CHARACTER_YOUNG_MAN:
                entry = 0;
                break;
            case SCENE_CHARACTER_VIOLET:
                entry = 0;
                break;
            case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                entry = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_DFFE:
                entry = 0;
                break;
            case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                entry = 0;
                break;
            case SCENE_CHARACTER_UNPLACED_E03E:
                entry = 0;
                break;
            case SCENE_CHARACTER_COACH:
                entry = 0;
                break;
            case SCENE_CHARACTER_ENNIO:
                entry = 0;
                break;
            case SCENE_CHARACTER_LUIS:
                entry = 0;
                break;
            case SCENE_CHARACTER_TRINITY:
                entry = 0;
                break;
            case SCENE_CHARACTER_TRINITY_BOUND:
                entry = 0;
                break;
            case SCENE_CHARACTER_PHANTOM_SABATA:
                entry = 0;
                break;
            default:
                entry = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, entry, 2, 1, 4);
        p->animationPhase = 0;
    }

    switch (p->animationPhase) {
        case 0:
            if (!DisplayAnimation_TestFinished(&p->drawable.common))
                break;
            switch (p->kind) {
                case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_ZAZIE:
                    entry = 7;
                    break;
                case SCENE_CHARACTER_SWORD_SHOP_CLERK:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_LADY:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_CARMILLA:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_CARMILLA_MEMORY:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_OLD_MAN:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_OLD_WOMAN:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_OLDER_GIRL:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_E2FE:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_SMITH:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_MARCELLO:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_DFCE:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_YOUNG_MAN:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_VIOLET:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_DFFE:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_UNPLACED_E03E:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_COACH:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_ENNIO:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_LUIS:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_TRINITY:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_TRINITY_BOUND:
                    entry = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    entry = 0;
                    break;
                default:
                    entry = 0;
                    break;
            }
            Actor_PlayAnimationEntry(p, entry, 1, 1, 4);
            p->animationPhase++;
            break;
        case 1:
            p->finished = p->animationPhase;
            break;
        default:
            break;
    }
}

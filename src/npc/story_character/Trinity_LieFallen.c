#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
void Trinity_LieFallen(void *context, struct SceneActor *p, s32 a2)
{
    struct SceneCharacterTrinityWork *trinity = &p->work.trinity;
    u32 animId;
    if (p->animationEntered) {
        u32 animId;
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                animId = 0xe;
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
        Actor_PlayAnimationEntry(p, animId, 2, 0, 6);
        trinity->dropHeight = 300;
        p->animationPhase = 0;
    }
    if (a2 != 1)
        return;
    switch (p->kind) {
        case SCENE_CHARACTER_TRINITY:
            animId = 0xe;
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
    Actor_PlayAnimationEntry(p, animId, 0, 0, 3);
    p->finished = 1;
}

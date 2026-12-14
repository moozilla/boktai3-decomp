#include "npc/story_character/scene_character.h"
#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 Callback_InvokeActor(void *, void *);
s32 SceneCharacter_IsTargetNearAndFacing(void *, void *, s32);
void SceneCharacter_IdleTalkablePose(void *context, struct SceneActor *p)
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
    }
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_SOLID);
    if ((u8)Callback_InvokeActor(p, p->query) != 1 &&
        SceneCharacter_IsTargetNearAndFacing(context, p, 0)) {
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_TALKABLE);
    }
}

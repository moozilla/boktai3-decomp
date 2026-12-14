#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
#include "global.h"
#include "npc/story_character/scene_character.h"

void *ActorAttachment_UpdateFromDescriptor(void *, void *, u32, u32, u32, u32, u32, u32);
s32 SceneCharacter_IsTargetNearAndFacing(struct SceneActorManager *, struct SceneActor *,
                                         s32);

void StoryCharacter_StartKind5Animation9AndAttach(struct SceneActorManager *ctx,
                                                  struct SceneActor *p, u32 a2)
{
    u32 r;
    u32 mask;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                r = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                r = 9;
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
    }

    if (SceneCharacter_IsTargetNearAndFacing(ctx, p, 0))
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_TALKABLE | SCENE_ACTOR_FLAG_NO_TALK_CUE);
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_SOLID);

    mask = a2 & 0x3f;
    if (mask == 0)
        p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 2, 0, mask,
                                                             mask, 0xfa, 0xfa);

    if (DisplayAnimation_TestFinished(&p->drawable.common))
        p->finished = 1;
}

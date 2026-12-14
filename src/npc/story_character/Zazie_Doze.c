#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"
#include "npc/story_character/scene_character.h"

s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);

void *ActorAttachment_UpdateFromDescriptor(void *, void *, u32, u32, u32, u32, u32, u32);
s32 SceneCharacter_IsTargetNearAndFacing(struct SceneActorManager *, struct SceneActor *,
                                         s32);

/* Motion 40: Zazie asleep on a bar stool at the inn (measured): her entry 9, a "Z" attachment
 * every 64 frames, talkable without a cue over her head. */
void Zazie_Doze(struct SceneActorManager *ctx, struct SceneActor *p, u32 frame)
{
    u32 entry;
    u32 mask;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                entry = 0;
                break;
            case SCENE_CHARACTER_ZAZIE:
                entry = 9;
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
    }

    if (SceneCharacter_IsTargetNearAndFacing(ctx, p, 0))
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_TALKABLE | SCENE_ACTOR_FLAG_NO_TALK_CUE);
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_SOLID);

    mask = frame & 0x3f;
    if (mask == 0)
        p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 2, 0, mask,
                                                             mask, 0xfa, 0xfa);

    if (DisplayAnimation_TestFinished(&p->drawable.common))
        p->finished = 1;
}

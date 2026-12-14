#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 ScalarApproach_StepSixteenth(s32, s32);
void Trinity_DriftUp(void *context, struct SceneActor *p)
{
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    if (p->animationEntered) {
        u32 entry;
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                entry = 0x10;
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
                entry = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, entry, 1, 1, 4);
        p->animationPhase = 0;
    }
    switch (p->animationPhase) {
        case 0:
            p->body.position.x = ScalarApproach_StepSixteenth(p->body.position.x, p->target.x);
            p->body.position.y = ScalarApproach_StepSixteenth(p->body.position.y, p->target.y);
            p->body.position.z = ScalarApproach_StepSixteenth(p->body.position.z, p->target.z);
            if (*(u32 *)&p->body.position == *(u32 *)&p->target &&
                p->body.position.z == p->target.z) {
                p->animationPhase++;
            }
            break;
        case 1:
            p->finished = 1;
            break;
    }
}

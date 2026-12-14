#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void Trinity_CrouchBriefly(void *context, struct SceneActor *p, s32 a2)
{
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        Actor_PlayAnimationEntry(p, 0, 2, 0, 4);
        p->animationPhase = 0;
        p->stateFrame = 0;
    }
    switch (p->animationPhase) {
        case 0: {
            u32 entry;
            if (p->stateFrame <= 10)
                break;
            switch (p->kind) {
                case SCENE_CHARACTER_TRINITY:
                    entry = 0x15;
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
                case SCENE_CHARACTER_UNPLACED_E03E:
                case SCENE_CHARACTER_COACH:
                case SCENE_CHARACTER_ENNIO:
                case SCENE_CHARACTER_LUIS:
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
        case 1:
            if (DisplayAnimation_TestFinished(&p->drawable.common)) {
                u32 zero = 0;
                Actor_PlayAnimationEntry(p, 0, 2, 0, 4);
                p->animationPhase++;
                p->stateFrame = zero;
            }
            break;
        case 2:
            if (a2 > 10) {
                p->finished = 1;
            }
            break;
    }
}

#include "npc/story_character/scene_character.h"

s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);

void PhantomSabata_FacingGesture(void *context, struct SceneActor *actor, u32 c)
{
    u32 anim;
    struct SceneCharacterEffects *effects = &actor->work.effects;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        if (effects->tag == 1) {
            switch (actor->kind) {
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
                    anim = 0;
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
                    anim = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    anim = 6;
                    break;
                default:
                    anim = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, anim, 1, 1, 4);
        } else {
            switch (actor->kind) {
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
                    anim = 0;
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
                    anim = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    anim = 0xd;
                    break;
                default:
                    anim = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, anim, 0, 1, 4);
        }
        actor->animationPhase = 0;
        actor->stateFrame = 0;
    } else {
        if (effects->tag == 1) {
            switch (actor->kind) {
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
                    anim = 0;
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
                    anim = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    anim = 6;
                    break;
                default:
                    anim = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, anim, 1, 1, 1);
        } else {
            switch (actor->kind) {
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
                    anim = 0;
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
                    anim = 0;
                    break;
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    anim = 0xd;
                    break;
                default:
                    anim = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, anim, 0, 1, 1);
        }
    }
    if (DisplayAnimation_TestFinished(&actor->drawable.common))
        actor->finished = 1;
}

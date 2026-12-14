#include "npc/story_character/scene_character.h"

s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
u8 *TimedSpriteEffect_Create(u8 *pos, u32 flag, s32 duration, s32 arg3, s32 arg4, s32 arg5,
                             s32 arg6, s32 arg7, u32 arg8);

void PhantomSabata_SwingScarf(void *context, struct SceneActor *actor, u32 c)
{
    u32 anim;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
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
                anim = 4;
                break;
            default:
                anim = 0;
                break;
        }
        Actor_PlayAnimationEntry(actor, anim, 2, 1, 4);
        actor->animationPhase = 0;
        actor->stateFrame = 0;
    }
    switch (actor->animationPhase) {
        case 0:
            if (actor->stateFrame > 0x3c) {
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
                        anim = 5;
                        break;
                    default:
                        anim = 0;
                        break;
                }
                Actor_PlayAnimationEntry(actor, anim, 2, 1, 4);
                actor->animationPhase++;
            }
            break;
        case 1:
            if (DisplayAnimation_TestFinished(&actor->drawable.common)) {
                s32 x = actor->body.position.x;
                s32 y = actor->body.position.y;
                s32 z = actor->body.position.z;
                struct ContactPosition position;
                struct ContactPosition *out = &position;
                x -= 0x20;
                y += 0x180;
                z += 0x20;
                out->x = x;
                out->y = y;
                out->z = z;
                TimedSpriteEffect_Create((u8 *)&position, 0xa0, 0x20, 1, 6, 0, 0, 0, 0);
                actor->animationPhase++;
            }
            break;
        case 2:
            actor->finished = 1;
            break;
    }
}

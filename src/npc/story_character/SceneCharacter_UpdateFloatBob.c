#include "global.h"
#include "engine/math/math_shift.h"
#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
// Adds a sine bob to the y position of floating story characters (effects tag 1) and starts animation 11 for kind 0x1D state 1; called from SceneCharact

extern s16 gSineTable[];

void SceneCharacter_UpdateFloatBob(void *context, struct SceneActor *actor)
{
    if (actor->work.effects.tag == 1) {
        SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_FREE_HEIGHT);
        ((struct ContactPosition *)actor->drawable.sequence.position)->y +=
            0x80 + (Math_ShiftTowardZero(gSineTable[(actor->stateFrame << 2) & 0xff] << 4, 12));
        if (actor->kind == SCENE_CHARACTER_PHANTOM_SABATA && actor->state == 1) {
            u32 animation;
            switch (actor->kind) {
                case SCENE_CHARACTER_PHANTOM_SABATA:
                    animation = 0xb;
                    break;
                case SCENE_CHARACTER_ITEM_SHOP_CLERK:
                case SCENE_CHARACTER_CARMILLA:
                case SCENE_CHARACTER_MARCELLO:
                case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
                case SCENE_CHARACTER_COACH:
                default:
                    animation = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, animation, 1, 0, 1);
        }
    } else if (actor->state == 0x54) {
        SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    }
}

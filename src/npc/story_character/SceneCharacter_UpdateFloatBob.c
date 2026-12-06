#include "global.h"
#include "engine/math/math_shift.h"
#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
// Adds a sine bob to the y position of floating story characters (effects tag 1) and starts animation 11 for kind 0x1D state 1; called from SceneCharact

extern const s16 gUnk_086149C4[];

void SceneCharacter_UpdateFloatBob(void *context, struct SceneActor *actor)
{
    if (((struct SceneCharacterEffects *)actor->unknown20)->tag == 1) {
        SceneActor_SetFlags(actor, 0x400);
        ((struct ContactPosition *)actor->drawable.sequence.position)->y +=
            0x80 + (Math_ShiftTowardZero(gUnk_086149C4[(actor->stateFrame << 2) & 0xff] << 4, 12));
        if (actor->variant == 0x1d && actor->state == 1) {
            u32 animation;
            switch (actor->variant) {
                case 0x1d:
                    animation = 0xb;
                    break;
                case 4:
                case 9:
                case 0x10:
                case 0x14:
                case 0x18:
                default:
                    animation = 0;
                    break;
            }
            Actor_PlayAnimationEntry(actor, animation, 1, 0, 1);
        }
    } else if (actor->state == 0x54) {
        SceneActor_SetFlags(actor, 0x400);
    }
}

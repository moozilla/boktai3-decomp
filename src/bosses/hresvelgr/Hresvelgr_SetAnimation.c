#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *actor, struct AnimSprite *anim,
                            struct AnimSpriteResource *data, u32 index, u32 row, u32 flags)
{
    struct StateActor *state = (struct StateActor *)actor;

    state->animationOffset = 0;
    state->animationSequence = index;
    Anim_SetKeyframes(anim, data, state->animationSequence, (u16)row, (u16)flags);
    if (!(flags & 1))
        state->animationCompletions = 0;
    if (actor->side == 0) {
        state->animationMirrored = 1;
        anim->flags |= 4;
    } else {
        state->animationMirrored = 0;
        anim->flags &= ~4;
    }
}

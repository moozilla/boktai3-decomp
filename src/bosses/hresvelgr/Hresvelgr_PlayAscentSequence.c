#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Anim_SetFrameDurationScale(void *, u32);
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);

void Hresvelgr_PlayAscentSequence(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *state = &actor->action;
    Hresvelgr_SetFlags(actor, 0x200000);
    actor->base.actionFlags |= 0xc;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        ActionState_Reset(state);
        ActionState_SetState(state, 0);
    }
    if (actor->base.animationFinished)
        Sound_PlaySong(0x3d9);
    switch (state->state) {
        case 0:
            if (state->frame == 0) {
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
                Anim_SetFrameDurationScale(&actor->animation, 0x80);
                state->frame = 1;
            }
            if (actor->base.body.position.y > 0x1fff) {
                Anim_SetFrameDurationScale(&actor->animation, 0x40);
                ActionState_AdvanceState(state);
            } else {
                s32 speed = 0x20;
                ContactPosition_Set(&actor->base.body.motion, 0, speed, 0);
            }
            break;
        case 1:
            actor->base.actionFinished = 1;
            break;
    }
}

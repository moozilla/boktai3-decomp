#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

/* tentative: rises, then dives until it lands and spawns a ground burst */

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, struct AnimSprite *,
                            struct AnimSpriteResource *, u32, u32, u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SetCosineScaledVelocity(void *, u32, u32);

void Hresvelgr_UpdateGroundSlam(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *action = &actor->action;
    struct ContactPosition pos;

    Hresvelgr_SetFlags(actor, 0x600040);
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        ActionState_Reset(action);
        Hresvelgr_SetHeading(actor, actor->base.playerBearings[0]);
    }
    switch (action->state) {
        case 0:
            if (action->frame == 0) {
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
                action->frame++;
            } else if (action->frame > 0x40)
                ActionState_SetState(action, 1);
            else
                action->frame++;
            break;
        case 1:
            if (action->frame == 0)
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0x13, 2, 4);
            else
                Hresvelgr_SetFlags(actor, 0x800000);
            if (++action->frame > 0x10)
                ActionState_SetState(action, 2);
            break;
        case 2:
            if (action->frame == 0) {
                Sound_PlaySong(0x3E2);
                action->frame++;
            }
            Hresvelgr_SetCosineScaledVelocity(actor, 0x10, action->frame << 2);
            if (actor->base.animationFinished) {
                ContactPosition_Set(&pos, actor->base.body.position.x, 0x200,
                                    actor->base.body.position.z);
                HresvelgrEffectPool_CreateEntry(&pos, actor->side << 6, 10, 4, 0x20);
                Sound_PlaySong(0x3DA);
                ActionState_SetState(action, 3);
            } else
                action->frame++;
            break;
        case 3:
            actor->base.actionFinished = 1;
            break;
    }
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

/* tentative: travels to the nearest active growth hazard, lands on it and resets its cooldown */

void Hresvelgr_SetAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
s32 SolarRoot_FindNearestActiveEntry(void *, struct ContactPosition *, struct ContactPosition *);
s32 Hresvelgr_SetTargetPosition(struct HresvelgrTravelActor *, struct ContactPosition *);
s32 Hresvelgr_UpdateTravel(struct HresvelgrTravelActor *);
void Anim_SetFrameDurationScale(void *, u32);
void SolarRoot_ResetEntryCooldown(void *, s32);

void Hresvelgr_UpdateHazardVisit(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    Hresvelgr_SetFlags(actor, 0x40);
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        gHresvelgrHazardIndex = SolarRoot_FindNearestActiveEntry(
            actor->hazards, &actor->base.body.position, &actor->target);
        if (gHresvelgrHazardIndex >= 0) {
            Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 4);
            Hresvelgr_SetTargetPosition(actor, &actor->target);
            actor->base.reactionPhase = 0;
            actor->base.reactionTimer = 0;
        } else {
            Hresvelgr_EnterPhase(actor, 2);
        }
    }
    if (actor->base.animationFinished)
        Sound_PlaySong(0x3D9);
    switch (actor->base.reactionPhase) {
        case 0:
            if (Hresvelgr_UpdateTravel(self)) {
                actor->base.reactionPhase = 1;
                actor->base.reactionTimer = 0;
            }
            break;
        case 1:
            if (actor->base.reactionTimer == 0) {
                Hresvelgr_SetAnimation(self, &self->animation, &self->animationData, 0x13, 1, 0);
                Anim_SetFrameDurationScale(&self->animation, 0x20);
                actor->base.reactionTimer++;
            }
            if (actor->base.animationFinished && actor->base.animationCompletions > 4) {
                SolarRoot_ResetEntryCooldown(self->hazards, gHresvelgrHazardIndex);
                Anim_SetFrameDurationScale(&self->animation, 0x40);
                Hresvelgr_EnterPhase(actor, 2);
            }
            break;
        case 2:
            actor->base.actionFinished = 1;
            break;
    }
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

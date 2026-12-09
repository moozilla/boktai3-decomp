#include "bosses/vanargand/scene_departure_display.h"
#include "engine/ram.h"

extern const u16 gEffectRandomSamples[];
void ActorMotion_AdvanceTowardScreenTarget(struct DepartureActor *, s32);

// confidence=low: called by VanargandHead_EnterMovementState.
void VanargandHead_UpdateMovingDisplay(struct DepartureActor *input, s32 time)
{
    struct DepartureActor *actor = input;
    u32 sample;
    DepartureActor_EnterDisplay(actor);
    ActorMotion_AdvanceTowardScreenTarget(input, actor->targetX);
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    sample = gEffectRandomSamples[gEffectRandomTableIndex];
    actor->jitter = sample & 1;
    ActorDisplay_UpdateScreenAnchor(input);
    ActorDisplay_UpdateForegroundSprite(input);
    ActorDisplay_UpdateAccentSprite(input);
    VanargandHead_EmitPeriodicParticles(input, time);
}

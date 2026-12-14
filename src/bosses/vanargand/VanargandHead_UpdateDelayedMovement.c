#include "bosses/vanargand/scene_departure_display.h"
#include "engine/ram.h"

extern u16 gEffectRandomSamples[];
s32 SceneMover_StepPastScreenX(struct DepartureActor *, s32, s32);

void VanargandHead_UpdateDelayedMovement(struct DepartureActor *input, s32 time)
{
    s32 completed = 0;
    struct DepartureActor *actor = input;
    u32 sample;
    DepartureActor_EnterDisplay(actor);
    if (time > 120)
        completed = SceneMover_StepPastScreenX(input, actor->targetX, 0x6000);
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    sample = gEffectRandomSamples[gEffectRandomTableIndex];
    actor->jitter = sample & 1;
    ActorDisplay_UpdateScreenAnchor(input);
    ActorDisplay_UpdateForegroundSprite(input);
    ActorDisplay_UpdateAccentSprite(input);
    VanargandHead_EmitPeriodicParticles(input, time);
    if (completed) {
        input->base.actionFinished = 1;
        actor->acceleration = 16;
    }
}

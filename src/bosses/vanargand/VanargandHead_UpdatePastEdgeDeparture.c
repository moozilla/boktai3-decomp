#include "bosses/vanargand/scene_departure_display.h"
#include "engine/ram.h"
// Empty four-byte leaf following the past-edge departure callback

extern const u16 gEffectRandomSamples[];
s32 SceneMover_StepPastScreenX(struct DepartureActor *, s32, s32);
void VanargandHead_UpdateIdleDisplay(struct DepartureActor *);

// confidence=low: departs past the left edge, then schedules destruction.
void VanargandHead_UpdatePastEdgeDeparture(struct DepartureActor *input, s32 time)
{
    s32 completed = 0;
    struct DepartureActor *actor = input;
    u32 sample;
    DepartureActor_EnterDisplay(actor);
    completed = SceneMover_StepPastScreenX(input, -40, 0x5000);
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    sample = gEffectRandomSamples[gEffectRandomTableIndex];
    actor->jitter = sample & 1;
    ActorDisplay_UpdateScreenAnchor(input);
    ActorDisplay_UpdateForegroundSprite(input);
    ActorDisplay_UpdateAccentSprite(input);
    VanargandHead_EmitPeriodicParticles(input, time);
    if (completed) {
        void (*callback)(void *) = (void (*)(void *))VanargandHead_UpdateIdleDisplay;
        input->callback = callback;
        input->stateTimer = 0;
        input->entered = 1;
        input->phase = 0;
        input->phaseTimer = 0;
        actor->acceleration = -16;
    }
}

void VanargandHead_UpdateDepartureNoOp(void)
{
}

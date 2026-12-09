#include "bosses/vanargand/scene_departure_display.h"
#include "engine/ram.h"

extern const u16 gEffectRandomSamples[];

// confidence=low: called by VanargandHead_EnterIdleState.
void VanargandHead_UpdateIdleDisplay(struct DepartureActor *input)
{
    struct DepartureActor *actor = input;
    u32 sample;
    DepartureActor_EnterDisplay(actor);
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    sample = gEffectRandomSamples[gEffectRandomTableIndex];
    actor->jitter = sample & 1;
    ActorDisplay_UpdateScreenAnchor(input);
    ActorDisplay_UpdateForegroundSprite(input);
    ActorDisplay_UpdateAccentSprite(input);
}

#ifndef GUARD_DEPARTURE_BURST_H
#define GUARD_DEPARTURE_BURST_H

#include "engine/ram.h"
#include "bosses/vanargand/scene_departure_display.h"

extern const u16 gEffectRandomSamples[];

static inline u16 DepartureBurst_NextBit(void)
{
    u32 sample;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    sample = gEffectRandomSamples[gEffectRandomTableIndex];
    return sample & 1;
}

void ActorEffect_SpawnRandomizedBurst(struct DepartureActor *, u32);
void ActorEffect_SpawnBurstAtAnchor(struct DepartureActor *, u32);

#endif

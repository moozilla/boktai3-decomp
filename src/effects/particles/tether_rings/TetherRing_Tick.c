#include "effects/particles/proximity_emitter.h"
s32 TetherRing_Tick(struct ProximityEmitter *emitter)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (emitter->particles[i].active != 0)
            TetherRing_TickParticle(&emitter->particles[i], emitter->particleResource);
    }
    Callback_InvokeActor(emitter, emitter->update);
    return 0;
}

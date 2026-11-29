#include "effects/particles/proximity_emitter.h"
void TetherRing_TickRise(struct ProximityEmitter *emitter)
{
    u32 frame;

    emitter->primary.sprite.flags &= ~1;
    frame = emitter->stateFrame + 1;
    emitter->stateFrame = frame;
    if ((u16)frame > 14) {
        emitter->primary.sprite.position.y = emitter->position.y + 30;
        emitter->stateFrame = 0;
        emitter->update = TetherRing_TickActive;
    } else {
        emitter->primary.sprite.position.y = emitter->position.y + frame * 2;
    }
    if ((++emitter->particleFrame & 1) == 0)
        TetherRing_EmitParticle(emitter, emitter->particleResource);
}

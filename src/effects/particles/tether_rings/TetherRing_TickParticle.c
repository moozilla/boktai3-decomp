#include "effects/particles/proximity_emitter.h"
void TetherRing_TickParticle(struct ProximityEmitterParticle *particle, void *resource)
{
    if (++particle->frame > 15) {
        particle->flags |= 1;
        particle->active = 0;
    } else {
        particle->position.x += particle->velocityX;
        particle->position.y += particle->velocityY;
        particle->position.z += particle->velocityZ;
        SpriteDrawable_SelectTileFrame(particle, resource, ((particle->frame >> 2) & 1) + 2);
    }
}

#include "effects/particles/proximity_emitter.h"
void TetherRing_TickParticle(struct ProximityEmitterParticle *particle, void *resource)
{
    if (++particle->frame > 15) {
        particle->sprite.flags |= 1;
        particle->active = 0;
    } else {
        particle->sprite.position.x += particle->velocityX;
        particle->sprite.position.y += particle->velocityY;
        particle->sprite.position.z += particle->velocityZ;
        SpriteDrawable_SelectTileFrame(particle, resource, ((particle->frame >> 2) & 1) + 2);
    }
}

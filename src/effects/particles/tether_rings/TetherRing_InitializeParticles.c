#include "effects/particles/proximity_emitter.h"
#include "engine/video/sprite_oam.h"
void TetherRing_InitializeParticles(struct ProximityEmitter *emitter)
{
    s32 i;

    emitter->particleResource = AnimData_FindEntry(0x1C1E);
    for (i = 0; i < 8; i++) {
        struct ProximityEmitterParticle *particle = &emitter->particles[i];
        struct SpriteDrawable *sprite = (void *)particle;

        ParticleSprite_Initialize(particle, emitter->particleResource, 0);
        Effect_SetOrigin(particle, -4, -4);
        SpriteDrawable_SelectTileFrame(particle, emitter->particleResource, 2);
        Effect_SetPalette(particle, 1);
        sprite->priority = 1;
        sprite->depthOffset = 20;
        sprite->flags |= 1;
        emitter->particles[i].active = 0;
    }
    emitter->nextParticle = 0;
    emitter->particleFrame = 0;
}

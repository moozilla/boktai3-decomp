#include "effects/particles/proximity_emitter.h"
#include "engine/math/monster_particle_random.h"
void TetherRing_EmitParticle(struct ProximityEmitter *emitter, void *resource)
{
    struct ProximityEmitterParticle *particle = &emitter->particles[emitter->nextParticle];
    const u16 *random;
    u32 index;
    s32 sampleX;
    s32 sampleY;
    s32 sampleZ;
    s32 sampleUp;

    SpriteDrawable_SelectTileFrame(particle, resource, 2);
    particle->sprite.flags &= ~1;
    random = (const u16 *)RANDOM_TABLE_ADDR;
    index = gRandomIndex + 1;
    index &= 1023;
    sampleX = random[index];
    particle->sprite.position.x = emitter->position.x + ((sampleX >> 4) & 255) - 127;
    index++;
    index &= 1023;
    sampleY = random[index];
    particle->sprite.position.y = emitter->position.y + (sampleY & 63);
    index++;
    index &= 1023;
    sampleZ = random[index];
    particle->sprite.position.z = emitter->position.z + ((sampleZ >> 4) & 255) - 127;
    particle->velocityX = 0;
    index++;
    index &= 1023;
    gRandomIndex = index;
    sampleUp = random[index];
    particle->velocityY = (sampleUp & 15) + 16;
    particle->velocityZ = 0;
    particle->frame = 0;
    particle->active = 1;
    if (++emitter->nextParticle > 7)
        emitter->nextParticle = 0;
}

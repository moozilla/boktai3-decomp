#include "ui/hud/level_advance_display.h"
#include "engine/math/monster_particle_random.h"

void LevelAdvanceDisplay_StartParticle(struct LevelAdvanceParticle *particle)
{
    const u16 *samples;
    s32 x;
    s32 y;
    s32 z;

    particle->sprite.flags &= ~1;
    samples = gRandomTable;
    x = (((s32)ParticleRandom_ReadDirectSample(samples) >> 3) & 127) - 63;
    particle->offsetX = x;
    y = (((s32)ParticleRandom_ReadDirectSample(samples) >> 3) & 63) + 64;
    particle->offsetY = y;
    z = (((s32)ParticleRandom_ReadDirectSample(samples) >> 3) & 127) - 63;
    particle->offsetZ = z;

    particle->sprite.position.x = gPlayers[0]->position.x + x;
    particle->sprite.position.y = gPlayers[0]->position.y + y;
    particle->sprite.position.z = gPlayers[0]->position.z + z;

    particle->velocityX = 0;
    particle->velocityY = (ParticleRandom_ReadDirectSample(samples) & 7) + 12;
    particle->velocityZ = 0;
    particle->frame = 0;
    particle->active = 1;
}

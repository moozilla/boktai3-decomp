#include "global.h"
#include "bosses/ratatosk/ratatosk_small_particle.h"

void SlotMotion_Initialize(struct ParticleConfig *);
void Sprite_InitUnlinked(struct ContactSwarmSprite *, void *, s32);

void Ratatosk_InitSmallParticle(struct ParticlePool *pool, struct Particle *e)
{
    SlotMotion_Initialize(&e->config);
    e->age = 0;
    e->fallDistance = 0;
    e->fallSpeed = 0;
    ZeroFill8(&e->velocity);
    Sprite_InitUnlinked(&e->sprite, &pool->graphics, 1);
}

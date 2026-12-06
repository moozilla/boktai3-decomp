#include "global.h"
#include "bosses/ratatosk/ratatosk_particle.h"

void Sprite_InitUnlinked(struct DisplaySequenceSprite *, void *, s32);
void Ratatosk_InitAnimatedParticle(struct RatatoskParticlePool *manager,
                                    struct RatatoskParticle *slot, s32 index)
{
    Ratatosk_InitAnimatedParticleParams(&slot->config);
    slot->age = 0;
    slot->fallDistance = 0;
    slot->fallSpeed = 0;
    ZeroFill8(&slot->velocity);
    Sprite_InitUnlinked(&slot->sprite, &manager->graphics, 1);
}

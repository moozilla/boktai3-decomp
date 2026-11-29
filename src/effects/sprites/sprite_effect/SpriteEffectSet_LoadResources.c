#include "global.h"
#include "effects/sprites/sprite_particle_pool.h"
void AnimData_Load(void *, u32);
void *ScriptProc_Start(u32, u32);
void SpriteEffectSet_LoadResources(struct SpriteParticlePool *pool)
{
    AnimData_Load(pool->spriteData, 0x863A);
    pool->sequenceResource = ScriptProc_Start(0x922E, 0x931E);
}

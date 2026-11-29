#include "global.h"
#include "engine/ram.h"
#include "effects/sprites/sprite_particle_pool.h"

void SpriteEffectSet_LoadResources(struct SpriteParticlePool *);

s32 SceneSpriteBurst_InitManager(struct SpriteParticlePool *pool)
{
    SpriteEffectSet_LoadResources(pool);
    gSpriteGroup = pool;
    return 0;
}

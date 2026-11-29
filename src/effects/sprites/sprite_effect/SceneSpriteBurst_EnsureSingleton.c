#include "global.h"
#include "engine/ram.h"
#include "effects/sprites/sprite_particle_pool.h"

s32 SceneSpriteBurst_InitManager(struct SpriteParticlePool *);
void SpriteGroup_UpdateEntries(void);
void SpriteGroup_RemoveSprites(void);

struct SpriteParticlePool *SceneSpriteBurst_EnsureSingleton(void)
{
    struct SpriteParticlePool *p;
    if (gSpriteGroup != 0)
        return gSpriteGroup;
    p = Task_Create(0xa, sizeof(*p));
    if (p != 0) {
        Task_SetCallbacks(p, SpriteGroup_UpdateEntries, SpriteGroup_RemoveSprites);
        if (SceneSpriteBurst_InitManager(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

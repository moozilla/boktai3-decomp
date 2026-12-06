#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

// confidence=low: loads the projectile resource and initializes sixteen linked widgets.

s32 ResourceHeader_Relocate(void *, void *);
s32 AnimSprite_InitLinked(void *, void *, u16, u32, u8, u8, u8, const void *);

s32 Hresvelgr_InitializeProjectilePool(struct HresvelgrProjectilePool *pool, s32 a, s32 b, s32 c)
{
    struct AnimSpriteResource *resource = ScriptProc_Start(0xCB05, 0xF771);
    struct ContactPosition position;
    struct HresvelgrProjectile *projectile;
    s32 i;

    if (!resource)
        return -1;
    pool->resource = *resource;
    ResourceHeader_Relocate(&pool->resource, resource);
    pool->explosionParameterA = a;
    pool->explosionParameterB = b;
    pool->explosionParameterC = c;
    ZeroFill8(&position);
    projectile = pool->projectiles;
    for (i = 0; i < 16; projectile++, i++) {
        AnimSprite_InitLinked(projectile, &pool->resource, 0, 0, 2, 0, 60, &position);
        Anim_SetKeyframes(projectile, &pool->resource, 33, 2, 0);
        projectile->sprite.flags |= 1;
        projectile->parameter = 0;
        projectile->delay = 0;
        projectile->state = NULL;
    }
    pool->count = 0;
#ifdef UBFIX
    // falls off the end; r0 is left over from the last Anim_SetKeyframes call (a positive
    // value on hardware), and Hresvelgr_CreateProjectilePool only tests < 0. On the port the
    // value was undefined, the pool was killed at creation and the boss never dropped its
    // impact projectiles (notes/port-differences_2026-12-06.md).
    return 0;
#endif
}

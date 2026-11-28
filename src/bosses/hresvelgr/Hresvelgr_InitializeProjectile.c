#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"

void Anim_SetKeyframes(void *, void *, u32, u32, u32);
void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, s32, s32);
struct HresvelgrProjectile *Hresvelgr_FindFreeProjectileSlot(void);
u32 Hresvelgr_SetFallingAttackState(struct HresvelgrProjectile *, void *);
void Hresvelgr_UpdateFallingProjectile(void);

u32 Hresvelgr_InitializeProjectile(struct ContactPosition *position, u32 delay, u32 parameter)
{
    struct HresvelgrProjectilePool *pool = gHresvelgrProjectilePool;
    struct HresvelgrProjectile *projectile;
    struct ContactPosition *current;

    if (!position)
        return 0;
    projectile = Hresvelgr_FindFreeProjectileSlot();
    if (!projectile)
        return 0;
    pool->count++;
    projectile->precisePosition = *position;
    ZeroFill8(&projectile->velocity);
    projectile->delay = delay;
    projectile->parameter = parameter;
    current = &projectile->sprite.position;
    *current = *position;
    Anim_SetKeyframes(projectile, &pool->resource, 33, 2, 0);
    if (projectile->delay) {
        projectile->sprite.flags |= 1;
    } else {
        ScaledShadow_Initialize(&projectile->shadow, current, 32, 32, 32, 32, 0x2000, 1, 8, 2, 0);
        ScaledShadow_SetGraphic(&projectile->shadow, 0x1C1B, 7);
        projectile->sprite.flags &= ~1;
    }
    return Hresvelgr_SetFallingAttackState(projectile, Hresvelgr_UpdateFallingProjectile);
}

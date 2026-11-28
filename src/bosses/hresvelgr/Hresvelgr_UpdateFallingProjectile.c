#include "global.h"
#include "engine/engine.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"
#include "scene/terrain/terrain_sampling.h"

// confidence=low: advances falling projectiles and switches to impact on terrain contact.

void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, s32, s32);
void Hresvelgr_EmitImpactExplosions(struct HresvelgrProjectile *);
void Hresvelgr_RepelNearbyTetherActor(struct HresvelgrProjectile *);
void Hresvelgr_UpdateProjectileImpact(struct HresvelgrProjectile *);
void Hresvelgr_SetFallingAttackState(void *, void (*)(struct HresvelgrProjectile *));

void Hresvelgr_UpdateFallingProjectile(struct HresvelgrProjectile *projectile)
{
    struct HresvelgrProjectilePool *pool = gHresvelgrProjectilePool;
    struct ContactPosition *position, *velocity;

    if (projectile->delay) {
        if (--projectile->delay == 0) {
            ScaledShadow_Initialize(&projectile->shadow, &projectile->sprite.position, 64, 64, 64,
                                    64, 6400, 1, 6, 1, 0);
            ScaledShadow_SetGraphic(&projectile->shadow, 0x1C1B, 7);
            projectile->sprite.flags &= ~1;
        }
        return;
    }
    if (!projectile->phase && projectile->sprite.position.y < 0x300) {
        Anim_SetKeyframes(projectile, &pool->resource, 34, 1, 0);
        projectile->phase++;
    }
    projectile->velocity.y--;
    position = &projectile->precisePosition;
    velocity = &projectile->velocity;
    position->x += velocity->x;
    position->y += velocity->y;
    position->z += velocity->z;
    projectile->sprite.position = projectile->precisePosition;
    Anim_Step(projectile, &pool->resource);
    if (projectile->precisePosition.y <= (u32)Terrain_SampleHeight(&projectile->precisePosition)) {
        Hresvelgr_EmitImpactExplosions(projectile);
        Hresvelgr_RepelNearbyTetherActor(projectile);
        Hresvelgr_SetFallingAttackState(projectile, Hresvelgr_UpdateProjectileImpact);
        return;
    }
    projectile->timer++;
}

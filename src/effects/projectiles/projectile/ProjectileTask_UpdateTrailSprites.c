#include "effects/projectiles/timed_effect_manager.h"
#include "engine/math/scene_vec_polar.h"

// Tentative: shrink the four radial trail sprites, hiding each after its fifteenth tick.
void ProjectileTask_UpdateTrailSprites(struct TimedEffectManager *manager,
                                       struct Task4E01Projectile *source)
{
    s32 direction;
    s32 i;
    direction = (u8)(((u16)source->params.direction + 0x70) >> 5) & 7;
    direction = ((direction + 5) & 7) << 5;
    for (i = 0; i < 4; i++) {
        if (manager->effects[i].active) {
            if (++manager->effects[i].timer > 14) {
                manager->effects[i].active = 0;
                manager->effects[i].sprite.flags |= 1;
            } else {
                s32 radius = (manager->effects[i].radius * (16 - manager->effects[i].timer)) >> 3;
                s32 offset = manager->effects[i].angleOffset + 256;
                s32 angle = (direction + offset) & 255;
                manager->effects[i].sprite.position = source->sprite.position;
                manager->effects[i].sprite.position.x +=
                    SceneVec_TruncateComponent(gUnk_086149C4[(angle + 64) & 255] * radius);
                manager->effects[i].sprite.position.z +=
                    SceneVec_TruncateComponent(gUnk_086149C4[angle & 255] * radius);
            }
        }
    }
}

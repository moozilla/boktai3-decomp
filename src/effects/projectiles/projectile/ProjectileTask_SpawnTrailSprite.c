#include "effects/projectiles/timed_effect_manager.h"
#include "scene/collision/contact_position.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/scene_vec_polar.h"
s32 Mod(s32, s32);
static inline s32 Rand2(s32 i)
{
    gRandomIndex = (i + 1) & 1023;
    return gRandomTable[(i + 1) & 1023];
}
// confidence=low: starts the next trail sprite slot at a random offset around the owner direction.
void ProjectileTask_SpawnTrailSprite(struct TimedEffectManager *manager,
                                     struct Task4E01Projectile *source)
{
    u16 mul;
    s32 angle;
    s32 random;
    s32 randomIndex;
    const u16 *table;
    int k2 = 0x100;
    manager->effects[manager->nextTrail].active = 1;
    manager->effects[manager->nextTrail].sprite.flags &= ~1;
    manager->effects[manager->nextTrail].timer = 0;
    table = gRandomTable;
    randomIndex = (gRandomIndex + 1) & 1023;
    random = (s32)table[randomIndex];
    manager->effects[manager->nextTrail].radius = ((random >> 3) & 0x7f) + 0x40;
    manager->effects[manager->nextTrail].angleOffset = Mod(Rand2(randomIndex), 0x60) - 0x30;
    angle = (u8)(((u16)source->params.direction + 0x70) >> 5) & 7;
    angle = ((angle + 5) & 7) << 5;
    angle = (angle + (manager->effects[manager->nextTrail].angleOffset + k2)) & 0xff;
    manager->effects[manager->nextTrail].sprite.position = source->sprite.position;
    mul = manager->effects[manager->nextTrail].radius;
    manager->effects[manager->nextTrail].sprite.position.x +=
        SceneVec_TruncateComponent(gUnk_086149C4[(angle + 0x40) & 0xff] * mul);
    manager->effects[manager->nextTrail].sprite.position.z += SceneVec_TruncateComponent(
        manager->effects[manager->nextTrail].radius * gUnk_086149C4[angle]);
    manager->nextTrail++;
    if (manager->nextTrail > 3)
        manager->nextTrail = 0;
}

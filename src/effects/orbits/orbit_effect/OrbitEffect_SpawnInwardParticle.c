#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "engine/math/monster_particle_random.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 Math_Atan2(s32, s32);
void SpriteEffectController_Create(void *, void *, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32,
                                   s32, s32, s32, s32, s32, s32);
static inline void Polar(struct OrbitEffectPosition *v, s32 angle, s32 speed)
{
    v->x = Math_ShiftTowardZero(gUnk_086149C4[(angle + 64) & 255] * speed, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gUnk_086149C4[angle] * speed, 12);
}

/* Spawns a spark within 512 units of the orb that flies toward it. */
void OrbitEffect_SpawnInwardParticle(struct OrbitEffect *effect)
{
    struct OrbitEffectPosition position, velocity;
    struct OrbitEffectPosition *spark = &position;
    struct OrbitEffectPosition *center = &effect->sprite.position;
    u32 angle;

    *spark = *center;
    spark->x += -512 + (u8)ParticleRandom_ReadDirectSample(gRandomTable) * 4;
    spark->z += -512 + (u8)ParticleRandom_ReadDirectSample(gRandomTable) * 4;

    angle = (u8)Math_Atan2(center->x - spark->x, center->z - spark->z);
    Polar(&velocity, angle, 32);
    SpriteEffectController_Create(&position, &velocity, 0x1C1E, 0xD43F, 0, 0, 17, 0, 2, 6, 0, 5, 0,
                                  0, 0, 0, -4, -4);
}

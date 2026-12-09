#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/math_shift.h"
#include "engine/math/monster_particle_random.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "scene/collision/packed_contact_vector.h"
#include "effects/projectiles/projectile_task.h"

struct OrbitElementSprites {
    u32 id[4];
};
static const struct OrbitElementSprites sOrbitEffectElementSprites = {{5, 7, 8, 7}};
static u32 sOrbitEffectProjectileResources[4] = {0xC, 0xD, 0x3, 0x7};
static u32 sOrbitEffectElementOffsets[4] = {5, 5, 1, 2};
void OrbitEffect_UpdateWideRadius(struct OrbitEffect *);
void OrbitEffect_UpdateNarrowRadius(struct OrbitEffect *);
void OrbitEffect_AdjustHeading(struct OrbitEffect *);
struct OrbitEffectPosition *Player_GetEffectivePosition(s32);
s32 Math_Atan2(s32, s32);
void Projectile_InitParameters(void *);
void Projectile_SetLaunchParameters(void *, u16, u32, u32, u32);
void Projectile_SetSpriteParameters(void *, u32, u32, u32);
void Projectile_SetCollisionParameters(void *, s32, u32, s32, s32, s32);
void Projectile_SetBehaviorMode(void *, u16);
void Projectile_SpawnAtPosition(void *, void *);
void SpriteProjectile_Create(void *, void *, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32, s32);
void Sound_PlaySong(u32);
static inline void Polar(struct OrbitEffectPosition *v, s32 angle, s32 speed)
{
    v->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gSineTable[angle & 255] * speed, 12);
}

s32 OrbitEffect_FireVolley(struct OrbitEffect *effect, s32 slot)
{
    if (effect->volley.lowered == 0)
        OrbitEffect_UpdateWideRadius(effect);
    else
        OrbitEffect_UpdateNarrowRadius(effect);
    OrbitEffect_AdjustHeading(effect);
    if (effect->params.homing == 0) {
        if (effect->frame > 29 && effect->volley.count > 0 && effect->params.kind == 2) {
            if (effect->volley.phase == 0) {
                struct Task4E01Params params;
                struct OrbitElementSprites sprites = sOrbitEffectElementSprites;
                u32 element = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 3;
                struct OrbitEffectPosition *target = Player_GetEffectivePosition(0);
                struct OrbitEffectPosition *center = &effect->sprite.position;
                s32 heading = (u8)Math_Atan2(target->x - center->x, target->z - center->z) + 192;
                u8 angle = heading + (effect->volley.count - 1) * 32;
                struct OrbitEffectPosition spawn;
                struct OrbitEffectPosition *origin;

                Projectile_InitParameters(&params);
                Projectile_SetLaunchParameters(&params, 0, 180, angle, 18);
                Projectile_SetSpriteParameters(&params, 0x5291, sprites.id[element], -1);
                Projectile_SetCollisionParameters(&params, 0, 0, effect->params.collisionX,
                                                  effect->params.collisionY,
                                                  effect->params.collisionZ);
                Projectile_SetBehaviorMode(&params, 2);
                params.unknown52 = 1;
                origin = &spawn;
                *origin = *center;
                origin->y += 128;
                Projectile_SpawnAtPosition(&params, &spawn);
                if (effect->volley.count == 5)
                    Sound_PlaySong(0x574);
            } else {
                u32 element = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 3;
                struct OrbitEffectPosition *target = Player_GetEffectivePosition(0);
                struct OrbitEffectPosition *center = &effect->sprite.position;
                s32 angle = Math_Atan2(target->x - center->x, target->z - center->z);
                s16 halfSpread = 96;
                struct OrbitEffectPosition velocity;
                struct PackedContactVector spawn;

                angle += effect->volley.count * 32 - halfSpread;
                Polar(&velocity, angle, 24);
                spawn = *(struct PackedContactVector *)&effect->sprite.position;
                spawn.y += 64;
                velocity.y = 54;
                SpriteProjectile_Create(&spawn, &velocity, 0xB07C, 0x99CB,
                                        sOrbitEffectProjectileResources[element], 30, 2, 0,
                                        sOrbitEffectElementOffsets[element] + 0x26B, 0, 0,
                                        effect->params.collisionX, effect->params.collisionY, 0, 0);
                if (effect->volley.count == 5)
                    Sound_PlaySong(0x575);
            }
            effect->volley.count--;
        }
        if (effect->frame == 90 && effect->volley.phase == 1)
            effect->volley.count = 5;
    }
    return 0;
}

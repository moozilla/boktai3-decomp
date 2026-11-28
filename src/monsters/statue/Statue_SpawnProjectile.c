#include "global.h"
#include "monsters/statue.h"
#include "engine/math/math_shift.h"

// Tentative family name. Spawns at position + (0, 300, 0), offset 128
// along direction * 64 + 192; sets projectile appearance 0x7e7c and sound 0x515.
// Collision arguments at 0x120-0x124 and movement argument at 0x136
// retain neutral names until their setter contracts are better understood.

extern const s16 gUnk_086149C4[];
void ProjectileConfig_Init(void *);
void ProjectileConfig_SetAppearance(void *, u32, u32, s32);
void ProjectileConfig_SetCollision(void *, u32, u32, s32, s32, s32);
void ProjectileConfig_SetCollisionExtents(void *, u32, u32, u32);
void ProjectileConfig_SetCollisionOffset(void *, s32, s32, s32);
void ProjectileConfig_SetMovement(void *, u32, u32, u32, s32);
void ProjectileConfig_SetAnimation(void *, u32, u32, u32);
s32 Projectile_SpawnFromConfig(void *, struct ContactPosition *);
void Sound_PlaySong(u32);

static inline void polar(struct ContactPosition *v, u8 angle, s32 radius)
{
    v->x = Math_ShiftTowardZero(gUnk_086149C4[(angle + 64) & 255] * radius, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gUnk_086149C4[angle] * radius, 12);
}

void Statue_SpawnProjectile(struct Statue *statue)
{
    u8 config[0x5c];
    struct ContactPosition delta;
    struct ContactPosition position;
    struct ContactPosition *raised = &position;
    *raised = statue->sprite.position;
    raised->y += 300;
    polar(&delta, (statue->facing << 6) + 192, 128);
    {
        struct ContactPosition *sum = &position;
        const struct ContactPosition *offset = &delta;

        position.x += delta.x;
        sum->y += offset->y;
        sum->z += offset->z;
    }
    ProjectileConfig_Init(config);
    ProjectileConfig_SetAppearance(config, 0x7e7c, 0, 0x229);
    ProjectileConfig_SetCollision(config, 0, 0x200000, statue->attackX, statue->attackY,
                                  statue->attackZ);
    ProjectileConfig_SetCollisionExtents(config, 64, 96, 64);
    ProjectileConfig_SetCollisionOffset(config, 0, -172, 0);
    ProjectileConfig_SetMovement(config, 0, 120, (u8)((statue->facing << 6) + 192),
                                 statue->unknown136);
    ProjectileConfig_SetAnimation(config, 0xa6cf, 5, 4);
    Projectile_SpawnFromConfig(config, &position);
    Sound_PlaySong(0x515);
}

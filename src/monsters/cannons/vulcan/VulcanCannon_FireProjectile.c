#include "monsters/cannons/vulcan_cannon_worker.h"
#include "effects/projectiles/projectile_pool.h"
void ProjectileConfig_Init(struct ProjectileConfig *);
void ProjectileConfig_SetAppearance(struct ProjectileConfig *, u32, u32, u32);
void ProjectileConfig_SetCollision(struct ProjectileConfig *, u32, u32, u32, u32, u32);
void ProjectileConfig_SetMovement(struct ProjectileConfig *, u32, u32, u32, u32);
void ProjectileConfig_SetAnimation(struct ProjectileConfig *, u32, u32, u32);

#define gSineTable gUnk_086149C4
extern const s16 gUnk_086149C4[];
static inline s32 scale(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}
static inline void polar(struct ContactPosition *v, s32 angle, s32 radius)
{
    v->x = scale(gSineTable[angle + 64] * radius);
    v->y = 0;
    v->z = scale(gSineTable[angle] * radius);
}
static inline void add(struct ContactPosition *a, struct ContactPosition *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}
void VulcanCannon_FireProjectile(struct VulcanCannon *p)
{
    struct ProjectileConfig config;
    struct ContactPosition position, offset;
    s32 facing = p->facing;
    s32 angle = 64;
    if (facing == 0)
        angle = 0;
    {
        struct ContactPosition *origin = &position;
        *origin = p->display.position;
        origin->y += 128;
    }
    polar(&offset, angle, 160);
    add(&position, &offset);
    ProjectileConfig_Init(&config);
    ProjectileConfig_SetAppearance(&config, 0x7e7c, 0, 0x1c2);
    ProjectileConfig_SetCollision(&config, 0, 0, p->attack, p->element, p->power);
    ProjectileConfig_SetMovement(&config, 0, 120, angle, p->speed);
    ProjectileConfig_SetAnimation(&config, 0xa6cf, 7, 0);
    Projectile_SpawnFromConfig(&config, &position);
}

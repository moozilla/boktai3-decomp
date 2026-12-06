#include "scene/collision/contact_position.h"
// Builds a projectile config in front of the puppy by facing and spawns it with sound 0x520; called by DragonPuppy_UpdateAttackTiming
#define gSineTable gUnk_086149C4
#include "global.h"

// confidence=low: a projectile spawn shaped like Statue_SpawnProjectile (Statue_SpawnProjectile):
// lifted 224 (direction 1 or 2) or 128, offset 160 along direction * 64 + 192.

struct ProjectileActor {
    u8 unk0[0x40];
    struct ContactPosition position;
    u8 unk48[0x120 - 0x48];
    s16 collisionArg0;
    s16 collisionArg1;
    s16 collisionArg2;
    u8 unk126[0x132 - 0x126];
    u8 direction;
    u8 unk133[3];
    s16 movementArg;
};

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

static inline s32 truncate12(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}

static inline void polar(struct ContactPosition *v, u8 angle, s32 radius)
{
    v->x = truncate12(gSineTable[(angle + 64) & 255] * radius);
    v->y = 0;
    v->z = truncate12(gSineTable[angle] * radius);
}

void DragonPuppy_FireProjectile(struct ProjectileActor *actor)
{
    u8 config[0x5c];
    struct ContactPosition delta;
    struct ContactPosition position;
    {
        struct ContactPosition *pos = &position;
        *pos = actor->position;
        if ((u8)(actor->direction - 1) <= 1)
            pos->y += 224;
        else
            pos->y += 128;
    }
    polar(&delta, (actor->direction << 6) + 192, 160);
    {
        struct ContactPosition *p = &position;
        const struct ContactPosition *first = &delta;
        position.x += first->x;
        p->y += delta.y;
        p->z += delta.z;
    }
    ProjectileConfig_Init(config);
    ProjectileConfig_SetAppearance(config, 0x7e7c, 0, 0x1b9);
    ProjectileConfig_SetCollision(config, 0, 0, actor->collisionArg0, actor->collisionArg1,
                                  actor->collisionArg2);
    ProjectileConfig_SetMovement(config, 0, 120, (u8)((actor->direction << 6) + 192),
                                 actor->movementArg);
    ProjectileConfig_SetAnimation(config, 0xa6cf, 2, 4);
    Projectile_SpawnFromConfig(config, &position);
    Sound_PlaySong(0x520);
}

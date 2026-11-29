#ifndef GUARD_EXPLOSION_EFFECT_H
#define GUARD_EXPLOSION_EFFECT_H

#include "global.h"
#include "engine/task.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_collider.h"

struct ExplosionEffect {
    struct Task task;
    struct DisplaySequenceSprite sprite;
    u8 graphics[0x1C];
    struct ContactCollider collider;
    u16 delay;
    u16 age;
};

typedef char ExplosionEffectSizeCheck[sizeof(struct ExplosionEffect) == 0xB8 ? 1 : -1];

s32 ExplosionEffect_Update(struct ExplosionEffect *);
u32 ExplosionEffect_Destroy(struct ExplosionEffect *);
void ExplosionEffect_InitSprite(struct DisplaySequenceSprite *, void *graphics,
                                const struct ContactPosition *, s32 palette);
void ExplosionEffect_InitCollider(struct ExplosionEffect *, struct ContactCollider *,
                                  u32 collisionId, s32 attack, s32, s32, s32);
/* Reaction flags and hit duration of the effects created with default parameters. */
#define EXPLOSION_EFFECT_REACTION_FLAGS 0x240004
#define EXPLOSION_EFFECT_HIT_DURATION 60

s32 ExplosionEffect_Init(struct ExplosionEffect *, struct ContactPosition *, u32 collisionId,
                         s32 attack, s32, s32, s32, s32 palette, u32 delay);

#endif

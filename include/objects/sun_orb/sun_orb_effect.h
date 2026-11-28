#ifndef GUARD_SUN_ORB_EFFECT_H
#define GUARD_SUN_ORB_EFFECT_H

#include "scene/collision/contact_collider.h"
#include "engine/task.h"

struct OrbitEffect;
typedef s32 (*OrbitEffectCallback)(struct OrbitEffect *, s32);
struct OrbitEffectPosition {
    s16 x, y, z, pad;
};
struct OrbitEffectParams {
    u16 unk_00, lifetime;
    s16 kind;
    s8 angle;
    u8 unk_07;
    struct OrbitEffectPosition *targetSource;
    u8 unk_0C, unk_0D;
    s16 collisionX, collisionY, collisionZ;
    s16 homing;
    u16 unk_16;
    s32 speed;
    OrbitEffectCallback callback;
};
struct OrbitEffectSprite {
    u32 flags;
    u8 unk_04[2], rotation, priority;
    u8 scaleX, scaleY;
    u8 unk_0A[2];
    void *animation;
    u16 frame;
    u8 unk_12[0xA];
    struct OrbitEffectPosition position;
    u8 unk_24[8];
};
struct OrbitTrailSprite {
    u32 flags;
    u8 unk_04[0x18 - 4];
    struct OrbitEffectPosition position;
    u8 unk_20[8];
    struct OrbitEffectPosition *target;
    u16 active, age;
    s16 angle, radius, velocityX, velocityZ;
};
struct OrbitVolleyState {
    s16 lowered, count, phase, unk_06;
};
struct OrbitEffect {
    u32 frame;
    u8 unk_04[8];
    struct OrbitEffectPosition velocity;
    struct OrbitEffectParams params;
    struct OrbitEffectSprite sprite, secondarySprite;
    u32 flags;
    u8 unk_90[0xA0 - 0x90];
    struct ContactCollider collider;
    struct OrbitVolleyState volley;
    void *resource;
    struct OrbitTrailSprite trails[12];
    u16 nextTrail, trailTimer;
    s32 scale;
    u32 unk_3A8;
};
struct OrbitEffectTarget {
    u8 unk_00[0x260];
    struct OrbitEffectPosition position;
    u8 unk_268[0x5C2 - 0x268];
    s16 active;
};
struct OrbitEffectManager {
    struct Task task;
    u32 activeSlots;
    u8 animation[0x38 - 0x1C]; /* shared by the slots' sprites */
    struct OrbitEffect slots[4];
    u32 unk_EE8, unk_EEC;
    s32 count;
    struct OrbitEffectTarget *target;
};

typedef char OrbitEffectSizeCheck[sizeof(struct OrbitEffect) == 0x3AC ? 1 : -1];
typedef char OrbitTrailSpriteSizeCheck[sizeof(struct OrbitTrailSprite) == 0x38 ? 1 : -1];

void RisingActorConfig_Initialize(struct OrbitEffectParams *);
void SunOrb_SetTargetSource(struct OrbitEffectParams *, u32);
s32 SunOrb_CreateAtPosition(struct OrbitEffectParams *, struct OrbitEffectPosition *);
struct OrbitEffectPosition *SunOrb_GetPosition(s32);
struct OrbitEffectPosition *SunOrb_GetPositionFromManager(struct OrbitEffectManager *, s32);
void SunOrb_SetUpdateCallback(struct OrbitEffectParams *, OrbitEffectCallback);
s32 RisingActor_AdvanceHeight(struct OrbitEffect *, s32);
s32 RisingActor_LowerHeight(struct OrbitEffect *, s32);
s32 OrbitEffect_FireVolley(struct OrbitEffect *, s32);
s32 OrbitEffect_UpdateExpansion(struct OrbitEffect *, s32);
s32 OrbitEffect_UpdateContraction(struct OrbitEffect *, s32);

void OrbitEffect_UpdateHomingTrail(struct OrbitTrailSprite *, void *resource);

#endif

#ifndef HOMING_EFFECT_H
#define HOMING_EFFECT_H
#include "global.h"
#include "player/player.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/task.h"

// Tentative: a pool of six particle effects (each four sprites) that drift around, home in on the
// player actor and apply an effect to it when they arrive. Owned by a task (struct EffectManager).

struct EffectVec {
    s16 x, y, z, pad;
};

struct EffectPackedVec {
    s32 x : 16, y : 16, z : 16, pad : 16;
};

struct EffectSprite {
    u32 flags; // bit 2/3: flip
    u8 pad4[4];
    u16 tile;
    u8 width, height;
    u8 pad0C[12];
    struct EffectVec position;
    u8 tail[8];
};

struct EffectAnim {
    const u16 *data;
    u8 flags, count, factor, rate;
    u16 frame, unused, scale, timer;
};

// Particle state (index into HomingEffect_ParticleCallbacks[type]): updated by the EffectParticle_Update* functions.
struct EffectParticle {
    u8 state, speed, angle;
    s8 drift;
    u16 timer, lifetime;
    struct EffectVec velocity, origin;
    struct EffectAnim anim;
    struct EffectSprite sprite;
};

struct Effect {
    u8 active, count, type, kind, soundDelay, pad;
    u16 timer;
    struct EffectParticle particles[4];
};

struct EffectGraphics {
    u32 pad;
    u16 base;
};

struct EffectManager {
    struct Task task;
    u32 mode, counter;
    struct EffectGraphics *graphics;
    void *animation;
    struct Effect effects[6];
    struct Player *actor;
};

// Screen-space boxes used for the arrival test.
struct EffectContext {
    struct EffectVec world, lower, upper, actorLower, actorUpper;
};

struct EffectAnimId {
    u16 id, pad;
};

typedef s32 (*EffectParticleUpdate)(struct EffectManager *, struct Effect *, s32, u32, u32,
                                    struct EffectContext *);

/* 0x02000040 */
extern struct EffectManager *gEffectManager;
extern s16 gUnk_086149C4[];
extern u32 gPlayerSlotStatus[4];
extern struct EffectAnimId HomingEffect_ImpactAnimations[][3];
extern u32 HomingEffect_HitSongs[];
extern u32 HomingEffect_LaunchSongs[];
extern void (*HomingEffect_HitCallbacks[])(void *, u32);
extern EffectParticleUpdate HomingEffect_ParticleCallbacks[][5];

void EffectManager_ClearGlobal(void);
u32 EffectManager_RemoveEffect(struct EffectManager *, struct Effect *);
s32 EffectManager_RemoveActiveEffects(void *);
u32 GunDelHell_Create(void *);
s32 EffectManager_UpdateParticles(struct EffectManager *, struct Effect *, struct EffectContext *);
s32 EffectManager_UpdateAll(struct EffectManager *);
s32 EffectManager_DestroyManager(struct EffectManager *);
s32 EffectManager_Init(struct EffectManager *, void *);
void *EffectManager_Create(void *, u32);

/* Engine helpers. */
void Sound_PlaySongChecked(u32);
void Anim_SetSequence(void *, void *, u32, u32, u32);
s32 Math_Atan2(s32, s32);
void Effect_Remove(void *);
void Effect_Initialize(void *, void *, u32);
void Effect_SetPalette(void *, u32);
void *AnimData_FindEntry(u32);
void *ScriptProc_Start(u32, u32);
void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void *, void *);
void Task_Kill(void *);

#endif

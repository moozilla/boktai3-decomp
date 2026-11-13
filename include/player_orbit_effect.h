#ifndef GUARD_PLAYER_ORBIT_EFFECT_H
#define GUARD_PLAYER_ORBIT_EFFECT_H
#include "player.h"
#include "engine.h"
#include "contact_collider.h"

struct PlayerOrbitResource {
    u32 words[8];
};

struct PlayerOrbitFrame {
    u16 frame, attributes;
};
struct PlayerOrbitDrawable {
    u8 unknown0[8];
    u32 flags;
    u8 unknownC[8];
    u16 frameIndex;
    u8 unknown16[4];
    u8 state, unknown1B[5];
    struct SceneVec position;
    u8 unknown28[0x12];
    u16 attributes;
    u8 unknown3C[0xC];
    void *attachment;
    u8 unknown4C[8];
    struct PlayerOrbitFrame *frames;
    u8 unknown58[8];
};

struct PlayerOrbitParticleMotion {
    u8 active, angle, riseSpeed, expandDelay, animationPhase, angularSpeed, lifetime, state;
    u16 radius, unknown32;
    u16 velocityX, velocityY, velocityZ, unknown3A; /* wrapping coordinate increments */
};
struct PlayerOrbitParticleData {
    u8 attribute, unknown1[7];
    union PlayerEffectPosition position;
    u8 unknown10[8];
    struct PlayerOrbitParticleMotion motion;
};
struct PlayerOrbitParticle {
    u32 flags;
    u8 unknown4[0xB], priority;
    struct PlayerOrbitParticleData data;
};
struct PlayerOrbitEffect {
    struct Task task;
    struct Player *owner;
    struct PlayerOrbitResource animationData;
    struct PlayerOrbitDrawable drawable;
    struct ContactCollider collider;
    u16 unknownF0, phaseFrame, recoveryStep, targetStatA;
    void *resource;
    struct PlayerOrbitParticle particles[16];
    u16 particleFrame, unknown4BE;
    u32 unknown4C0;
    void (*updateState)(struct PlayerOrbitEffect *);
};

typedef char PlayerOrbitParticleSizeCheck[sizeof(struct PlayerOrbitParticle) == 0x3C ? 1 : -1];
typedef char PlayerOrbitEffectSizeCheck[sizeof(struct PlayerOrbitEffect) == 0x4C8 ? 1 : -1];

void SpriteDrawable_SelectTileFrame(void *, void *, u32);
void PlayerBurst_SetStateCallback(struct PlayerOrbitEffect *, void (*)(struct PlayerOrbitEffect *));
void PlayerOrbitEffect_UpdateParticle(struct PlayerOrbitEffect *, struct PlayerOrbitParticle *);
void PlayerBurst_UpdateParticle(struct PlayerOrbitEffect *, struct PlayerOrbitParticle *);
void PlayerOrbitEffect_SpawnParticle(struct PlayerOrbitEffect *, struct SceneVec *, s32);
void PlayerOrbitEffect_UpdateStatTransfer(struct PlayerOrbitEffect *);
void PlayerTransition_StepReveal(struct PlayerOrbitEffect *);
static inline s32 TruncateOrbitOffset(s32 value)
{
    return value >= 0 ? value >> 12 : -(-value >> 12);
}
#endif

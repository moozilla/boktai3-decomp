#ifndef GUARD_SWORD_TASK_H
#define GUARD_SWORD_TASK_H

#include "scene/collision/contact_swarm.h"
#include "player/target_registry/target_registration.h"

struct Player;
struct SwordTask;

struct SwordComponent;

/* Each component keeps the state and movement used by its own update
 * after its sprite, graphics and two colliders. */
struct SwordComponentMotion {
    u16 fieldF0;
    u16 fieldF2;
    u16 fieldF4;
    u8 padF6[0x2];
    u16 fieldF8;
    u16 fieldFA;
    u16 fieldFC;
    u8 padFE[0x2];
    s16 velocityX;
    u16 velocityY;
    s16 velocityZ;
    u8 pad106[0x4];
    u16 field10A;
    u8 pad10C[0xC];
    u8 index, entryFlags, angle;
    u8 pad11B[0x3];
    u8 active, phase;
    u8 pad120[0x6];
    u16 field126;
    s16 field128;
    u8 field12A;
    u8 field12B;
    u8 blinkElapsed, blinkDuration;
    u8 entryReset;
    u8 pad12F[0x5];
    /* A flight segment runs from origin to destination; delta is their difference. */
    struct ContactPosition destination, origin, delta;
    struct ContactPosition homeOffset, targetSnapshot;
    struct ContactPosition *target;
    struct SwordTask *parent;
    void (*update)(struct SwordComponent *);
    u32 field168;
    void (*restUpdate)(struct SwordComponent *);
    void (*bobUpdate)(struct SwordComponent *);
    void (*waveUpdate)(struct SwordComponent *);
    void (*thrustUpdate)(struct SwordComponent *);
    void (*lungeUpdate)(struct SwordComponent *);
    u32 field180;
    s32 timer;
    u8 targetAngle, orbitAngle;
    s8 orbitDirection, turnSteps;
    u8 pad18C;
    s8 rotationStep;
    u8 pad18E[6];
};

struct SwordComponent {
    struct DisplaySequenceSprite sprite;
    struct ContactSwarmGraphics graphics;
    struct ContactCollider attack;
    struct ContactCollider body;
    struct SwordComponentMotion motion;
};

/* Sword_Create allocates one task and Sword_UpdateComponents dispatches these four children. */
struct SwordTask {
    u8 unknown0[0x60];
    struct Player *target;
    u16 field64, field66, field68, field6A, field6C, field6E, field70;
    u8 unknown72[0xC];
    s16 health, body80, field82, field84, rewardParameter, body88, body8A;
    u8 field8C, controlFlags, field8E, field8F, field90, field91;
    u8 state; /* 0 idle, 1 run update (Sword_DispatchState) */
    u8 phase; /* enum SwordTaskMode (phase_object.h) */
    u8 unknown94[0x6];
    u16 field9A;
    s16 field9C; /* frames until the body palette is restored */
    u8 field9E, field9F;
    u8 flash, burstsRemaining, entryReset, unknownA3;
    u16 experience;
    u8 unknownA6[2];
    struct ContactSwarmSprite segments[4];
    struct ContactSwarmGraphics segmentGraphics[4];
    struct ContactCollider segmentAttacks[4];
    struct ContactCollider segmentBodies[4];
    u8 unknown468[0x54];
    struct SwordComponent components[4];
    u8 unknownB0C[0x4C];
    struct DisplaySequenceState sequence;
    struct DisplaySequenceSprite sprite;
    struct ContactSwarmGraphics graphics;
    u8 shadow[0x6C];
    struct ContactCollider attack;
    struct ContactCollider body;
    u8 unknownCC4[0x4];
    void *update;
    u8 unknownCCC[0x4];
    void *onContact;
    u8 unknownCD4[0x14];
    void *attackUpdate; /* the attack state the components join after orbiting */
    u32 fieldCEC;
    void *colorUpdate;
    u8 unknownCF4[0x4];
    u32 duration;
    u8 unknownCFC[0x8];
    s16 attackD04[2], attackD08[2], attackD0C[2], attackD10[2];
    s16 fieldD14, bodyD16, fieldD18, fieldD1A, bodyD1C, bodyD1E;
    s16 attackD20, attackD22, attackD24, attackD26;
    u8 unknownD28[4];
    u8 count, angle;
    u16 defeatFrame;
    u16 palette[16];
    u8 unknownD50[0x2];
    u8 fieldD52, fieldD53, defeated, variant;
    u16 paletteBank;
    u16 animation;
    u8 unknownD5A[2];
    u16 initialHealth;
    u8 parameter;
    u8 burstIndex;
    u32 hitAttributes, hitReactionFlags, unknownD68;
    s32 defeatScript, arguments[2];
    u16 damage, damageKind, objectId;
    u8 fieldD7E, unknownD7F;
    s32 ticks;
    u8 unknownD84[2];
    u16 fieldD86;
    struct MotionTarget motionTarget; /* +0xD88 */
    u8 unknownD98[0xC];
};

/* Switches a component to another action and queues its entry action. */
static inline void SwordComponent_SetAction(struct SwordComponent *component, u8 active, u8 action)
{
    component->motion.active = active;
    component->motion.phase = action;
    component->motion.entryFlags |= active;
}

typedef char SwordComponentSizeCheck[sizeof(struct SwordComponent) == 0x194 ? 1 : -1];
typedef char SwordTaskSizeCheck[sizeof(struct SwordTask) == 0xDA4 ? 1 : -1];

/* Bit of controlFlags and motion.entryFlags set while a state still has its entry action to run. */
enum { SWORD_ENTRY_PENDING = 1 };

static inline u8 SwordComponent_IsActive(const struct SwordComponent *component)
{
    return component->motion.active;
}

static inline void Sword_SetEntryFlags(u8 *field, u8 bits)
{
    bits |= *field;
    *field = bits;
}

/* The task dispatcher reads state. Phase selects the active action.
 * Even a return to the idle state queues a fresh entry. */
static inline void Sword_SetState(struct SwordTask *actor, u8 state, u8 phase)
{
    actor->state = state;
    actor->phase = phase;
    Sword_SetEntryFlags(&actor->controlFlags, SWORD_ENTRY_PENDING);
}

void Sword_UpdateDefeatBurst(struct SwordTask *actor);
void Sword_DispatchState(struct SwordTask *actor);

/* Consumes a pending entry action and restarts its progress. */
static inline u8 SwordComponent_TakeEntry(struct SwordComponent *component)
{
    u32 mask = SWORD_ENTRY_PENDING;
    u32 flags = component->motion.entryFlags;
    if (mask & flags) {
        u32 remaining = ~mask;
        remaining &= flags;
        component->motion.entryFlags = remaining;
        component->motion.entryReset = 0;
        return 1;
    }
    return 0;
}

#endif

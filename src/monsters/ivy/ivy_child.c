#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "player/defeat_rewards.h"
#include "monsters/sword/sword_wave_component.h"
#include "global.h"
#include "engine/engine.h"
#include "script/script_utility.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/contact_collider.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "scene/collision/packed_contact_vector.h"
#include "monsters/ivy/phase_object.h"
#include "engine/math/monster_particle_random.h"

extern s16 gSineTable[];

void TargetMotion_UpdateFlashingExit(struct SwordComponent *);

void ScaledShadow_Disable(void *);

s32 SparkParticle_Spawn(const void *, u8, const void *, s32, s32, s32, s32, u32);

s32 Bestiary_GetEntryForActor(u32 kind, s32 variant);

void Bestiary_UnlockEntry(u32);

s32 Mod(s32, s32);

static inline u8 Sword_TakeDefeatEntry(struct SwordTask *actor)
{
    u8 mask = SWORD_ENTRY_PENDING;
    if (mask & actor->controlFlags) {
        actor->controlFlags &= ~mask;
        actor->entryReset = 0;
        return 1;
    }
    return 0;
}

static inline s32 Sword_ScaleOffset(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

/* Shut down the four segments, then run six passes over five spark
 * offsets. The color callback remains active throughout the burst. */
void Sword_UpdateDefeatBurst(struct SwordTask *actor)
{
    if (Sword_TakeDefeatEntry(actor)) {
        s32 i;
        for (i = 0; i < 4; i++) {
            if (SwordComponent_IsActive(&actor->components[i])) {
                struct SwordComponentMotion *motion = &actor->components[i].motion;
                SwordComponent_SetAction(&actor->components[i], 1, 5);
                motion->update = TargetMotion_UpdateFlashingExit;
            }
        }

        for (i = 0; i < 4; i++) {
            if (!(actor->segments[i].flags & 1)) {
                actor->segments[i].flags |= 1;
                actor->segmentAttacks[i].flags |= CONTACT_COLLIDER_DISABLED;
                actor->segmentBodies[i].flags |= CONTACT_COLLIDER_DISABLED;
            }
        }

        actor->attack.flags |= CONTACT_COLLIDER_DISABLED;
        actor->body.flags |= CONTACT_COLLIDER_DISABLED;
        actor->defeatFrame = 0;
        actor->burstIndex = 0;
        actor->flash = 0;
        actor->burstsRemaining = 30;
        Player_AddExperience(actor->experience);
        Player_RefreshLifeState(actor->hitAttributes, actor->rewardParameter);
        actor->defeated = 1;
    }
    if (actor->colorUpdate)
        Callback_InvokeActor(actor, actor->colorUpdate);
    if (Mod(actor->defeatFrame, 2) == 0) {
        struct PackedContactVector range;
        struct ContactPosition position;
        struct ContactPosition offset;
        actor->sprite.flags |= 1;
        actor->flash = 0;
        actor->burstsRemaining--;
        range.x = 60;
        range.y = 60;
        range.z = 40;
        position = actor->sprite.position;
        ZeroFill8(&offset);
        switch (actor->burstIndex) {
            case 0:
                offset.z = offset.x = -120;
                actor->burstIndex++;
                Sound_PlaySong(366);
                break;

            case 1:
                offset.z = offset.x = -75;
                actor->burstIndex++;
                break;

            case 2:
                offset.z = offset.x = -30;
                actor->burstIndex++;
                break;

            case 3:
                offset.z = offset.x = 15;
                actor->burstIndex++;
                break;

            case 4:
                offset.z = offset.x = 60;
                actor->burstIndex = 0;
                break;
        }

        position.x =
            (Sword_ScaleOffset(offset.x * gSineTable[(actor->sprite.attribute + 64) & 255]) +
             Sword_ScaleOffset(offset.z * gSineTable[actor->sprite.attribute])) +
            position.x;
        position.z =
            (Sword_ScaleOffset(-(offset.x * gSineTable[actor->sprite.attribute])) +
             Sword_ScaleOffset(offset.z * gSineTable[(actor->sprite.attribute + 64) & 255])) +
            position.z;
        SparkParticle_Spawn(&position, 2, &range, 0, 0, 22, 2, 1);
        if (!actor->burstsRemaining) {
            ScaledShadow_Disable(actor->shadow);
            Sword_SetState(actor, 0, 0);
            if (actor->target->kind != 4 && actor->defeatScript) {
                s32 values[8];
                struct ScriptUtilityArguments arguments;
                values[0] = actor->sprite.position.x;
                values[1] = actor->sprite.position.y;
                values[2] = actor->sprite.position.z;
                values[3] = actor->arguments[0];
                values[4] = actor->arguments[1];
                values[5] = -1;
                values[6] = -1;
                values[7] = -1;
                arguments.count = 8;
                arguments.values = values;
                Script_Call(actor->defeatScript, &arguments);
                Bestiary_UnlockEntry(Bestiary_GetEntryForActor(11, actor->variant));
            }
        }
    } else {
        actor->sprite.flags &= ~1;
        actor->flash++;
    }
    actor->defeatFrame++;
}

/* The inactive slot in the two-state dispatcher. */

void Ivy_OnUpdateIdle(void)
{
}

s32 Callback_InvokeActor(void *, void *);

void Ivy_UpdateGroundHeight(void *);

void Ivy_UpdateActions(struct PhaseObject *p)
{
    if (p->update) {
        Callback_InvokeActor(p, p->update);
        if (p->secondaryUpdate)
            Callback_InvokeActor(p, p->secondaryUpdate);
        Ivy_UpdateGroundHeight(p);
    }
}

static void (*sIvyChildStateHandlers[])() = {
    Ivy_OnUpdateIdle,
    Ivy_UpdateActions,
};

void Ivy_DispatchState(struct SwordTask *actor)
{
    u32 blocked = 0x10;
    if (!(actor->controlFlags & blocked))
        Callback_InvokeActor(actor, sIvyChildStateHandlers[actor->state]);
}

void Ivy_OnChildDestroy(void)
{
}

struct SwordContact {
    u8 pad0[0x6];
    u16 flags;
    u8 pad8[0x4];
    u16 pos[3];
    u8 pad12[0x22 - 0x12];
    u16 force;
    u8 pad24[0x34 - 0x24];
    u32 contactFlags;
    u8 pad38[0x3e - 0x38];
    u16 damage;
    u8 pad40[0x42 - 0x40];
    u8 direction;
    u8 pad43[0x44 - 0x43];
    u16 responseValue;
};

struct SwordContactOwner {
    u8 unknown0[0xD1A];
    s16 contactHundredths;
    u8 unknownD1C[0x3C];
    u16 palette;
};

struct SwordComponentOnChildContact {
    u8 pad0[0xc];
    u8 *animation;
    u8 pad10[0x52 - 0x10];
    u16 field52;
    u8 pad54[0x6a - 0x54];
    u16 force;
    u8 pad6c[0xa6 - 0x6c];
    u16 fieldA6;
    u8 padA8[0xe0 - 0xa8];
    u16 disabled;
    u8 padE2[0x100 - 0xe2];
    s16 velocityX;
    u8 pad102[2];
    s16 velocityZ;
    u8 pad106[0x10a - 0x106];
    s16 health;
    u8 pad10c[0x119 - 0x10c];
    u8 flags;
    u8 direction;
    u8 pad11b[0x11e - 0x11b];
    u8 active;
    u8 phase;
    u8 pad120[0x128 - 0x120];
    u16 paletteTimer;
    u8 pad12a[0x160 - 0x12a];
    struct SwordContactOwner *owner;
    void (*update)(void);
    void (*paletteUpdate)(void);
    u8 pad16c[0x174 - 0x16c];
    void (*returnUpdate)(void);
    void (*thrustUpdate)(void);
    void (*lungeUpdate)(void);
    u8 pad180[0x184 - 0x180];
    u32 timer;
    u8 unknown188[0xC];
};

void Collision_CalculateDamageResponse(void *, void *);

void PlayerStats_AddContactHundredths(void *, void *, s32);

void Sword_SetTrajectoryFromCurrentPosition(void *);

void Sword_UpdateComponentPaletteRestore(void);

void Sword_DecelerateReturn(void);

void Sword_UpdateThrustDelay(void);

void Sword_UpdateThrustExtension(void);

void Sword_UpdateLungeSpinup(void);

void Sword_UpdateSpinningLunge(void);

void Sword_DampTargetReturn(void);

void ActorPhase_DampMovement(void);

void TargetMotion_AdvanceFollowSegment(void);

static inline u32 Sword_ContactFlags(struct SwordContact *contact, u32 mask)
{
    return contact->contactFlags & mask;
}

static inline void Sword_SetChildState(struct SwordComponentOnChildContact *child, u8 active,
                                       u8 phase)
{
    child->active = active;
    child->phase = phase;
    child->flags |= active;
}

static inline void Sword_ContactDisplacement(struct ContactPosition *out,
                                             const struct ContactPosition *target,
                                             const struct ContactPosition *source)
{
    out->x = source->x - target->x;
    out->y = source->y - target->y;
    out->z = source->z - target->z;
}

static inline u32 Sword_GetPhase(struct SwordComponentOnChildContact *child, u8 **field)
{
    u32 value = child->phase;
    *field = &child->phase;
    return value;
}

static inline void Sword_BeginContactReturn(struct SwordComponentOnChildContact *child,
                                            u8 *phaseField)
{
    u32 phase = *phaseField;
    if (phase == 2) {
        child->timer = 0x80;
        child->returnUpdate = Sword_DecelerateReturn;
    } else if (phase == 3) {
        child->timer = 0x14;
        child->thrustUpdate = ActorPhase_DampMovement;
    } else if (phase == 4) {
        child->timer = 0x64;
        child->lungeUpdate = Sword_DampTargetReturn;
    }
}

void Ivy_OnChildContact(struct SwordContact *source, struct SwordContact *target,
                        struct SwordComponentOnChildContact *child)
{
    struct ContactPosition displacement;
    s16 *health;
    struct SwordContactOwner *owner;
    u32 phaseSnapshot;
    u8 *phase;

    owner = child->owner;
    health = &child->health;
    if (*health <= 0)
        return;
    if (Sword_ContactFlags(source, 0x2000))
        return;
    if (child->disabled)
        return;
    Collision_CalculateDamageResponse(source, target);
    target->responseValue = source->responseValue;
    if (child->paletteUpdate == 0 && target->damage != 0) {
        child->paletteTimer = 8;
        child->paletteUpdate = Sword_UpdateComponentPaletteRestore;
        AnimData_SelectPaletteBank(child->animation, owner->palette);
        *health -= target->damage;
        PlayerStats_AddContactHundredths(source, target, owner->contactHundredths);
        if (*health <= 0) {
            Sword_SetChildState(child, 1, 5);
            child->update = TargetMotion_UpdateFlashingExit;
            Sound_PlaySong(0x13E);
            return;
        }
    }

    phaseSnapshot = Sword_GetPhase(child, &phase);
    if ((phaseSnapshot == 2 && child->returnUpdate != Sword_DecelerateReturn) ||
        (phaseSnapshot == 3 && (child->thrustUpdate == Sword_UpdateThrustDelay ||
                                child->thrustUpdate == Sword_UpdateThrustExtension)) ||
        (phaseSnapshot == 4 && (child->lungeUpdate == Sword_UpdateLungeSpinup ||
                                child->lungeUpdate == Sword_UpdateSpinningLunge ||
                                child->lungeUpdate == TargetMotion_AdvanceFollowSegment))) {
        Sword_SetTrajectoryFromCurrentPosition(child);
        Sword_BeginContactReturn(child, phase);

        if (source->flags & 0x100) {
            child->direction = source->direction;
        } else {
            Sword_ContactDisplacement(&displacement, (void *)target->pos, (void *)source->pos);
            if (displacement.x == 0 && displacement.z == 0) {
                gRandomIndex = (gRandomIndex + 1) & 0x3FF;
                child->direction = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            } else {
                child->direction = Math_Atan2(displacement.x, displacement.z);
            }
        }
        child->fieldA6 = 1;
        child->field52 = 1;
        child->force = source->force;
        child->velocityX = gSineTable[(child->direction + 0x40) & 0xFF] >> 7;
        child->velocityZ = gSineTable[child->direction] >> 7;
        Sound_PlaySong(0x170);
    } else {
        if (target->damage != 0)
            Sound_PlaySong(0x13E);
        else
            Sound_PlaySong(0x190);
    }
}

/* The same child runs the blend, neutral approach, and bobbing callbacks. */
struct IvyChildPulse {
    u32 flags;
    u8 unknown4[2];
    u8 rotation, unknown7;
    s8 blendLow, blendHigh;
    u8 unknownA[0x12];
    s16 x, y, z;
    u8 unknown22[0x2C];
    u16 flags4E;
    u8 unknown50[0x52];
    u16 flagsA2;
    u8 unknownA4[0x4E];
    u16 verticalVelocity;
    u8 unknownF4[6];
    u16 verticalAcceleration;
    u8 unknownFC[0x1D];
    u8 entryFlags;
    u8 unknown11A[4];
    u8 active, phase;
    u8 unknown120[0x14];
    u16 endX;
    s16 endY;
    u16 endZ, unknown13A;
    u16 startX, startY, startZ, unknown142;
    s16 dx, dy, dz;
    u8 unknown14A[0x12];
    u8 *parent;
    u8 unknown160[4];
    void (*update)(void);
    u8 unknown168[4];
    void (*blendUpdate)(struct IvyChildPulse *);
    void (*orbitUpdate)(void);
    u8 unknown174[0xC];
    u32 bobTicks, orbitDelay;
    u8 unknown188[2];
    s8 orbitDirection;
    u8 unknown18B[3];
    s8 blendLowStep, blendHighStep;
};

typedef char IvyChildPulseSizeCheck[sizeof(struct IvyChildPulse) == 0x190 ? 1 : -1];

void Ivy_UpdateChildBobbing(struct IvyChildPulse *s)
{
    if ((s->bobTicks & 3) == 0)
        s->verticalVelocity += s->verticalAcceleration;
    if (--s->bobTicks == 0) {
        s->verticalAcceleration = -s->verticalAcceleration;
        s->bobTicks = 0x28;
    }
    s->y += s->verticalVelocity;
}

void Sound_PlaySong(u32 song); /* m4aSongNumStart, remembering the song per track unless muted */

void Ivy_ApproachChildBlend(struct IvyChildPulse *p);

void Ivy_BeginChildPulse(struct IvyChildPulse *p)
{
    p->rotation = 0x80;
    p->blendLow = 0x7f;
    p->blendHigh = 1;
    p->blendLowStep = -8;
    p->blendHighStep = 0x10;
    p->blendUpdate = Ivy_ApproachChildBlend;
    Sound_PlaySong(0x16d);
}

void ActorPhase_ApproachNeutral(struct IvyChildPulse *p);

void Ivy_ApproachChildBlend(struct IvyChildPulse *p)
{
    s32 a = p->blendLow, b = p->blendHigh;
    if (a > 64) {
        a += p->blendLowStep;
        if (a < 64)
            a = 64;
    }
    if (b < 127) {
        b += p->blendHighStep;
        if (b > 127)
            b = 127;
    }
    p->blendLow = a;
    p->blendHigh = b;
    if (b == 127) {
        p->blendLow = 64;
        p->blendHighStep = -16;
        p->blendUpdate = ActorPhase_ApproachNeutral;
    }
}

void Ivy_BeginChildPulse(struct IvyChildPulse *p);

void IvyChild_UpdateAfterBob(void);

void ActorPhase_ApproachNeutral(struct IvyChildPulse *p)
{
    s32 phase = p->blendHigh;
    if (phase > 64) {
        phase += p->blendHighStep;
        if (phase < 64)
            phase = 64;
    }
    p->blendHigh = phase;
    if (phase == 64) {
        u32 random;
        p->blendUpdate = Ivy_BeginChildPulse;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
        random &= 1;
        p->orbitDirection = random ? 1 : -1;
        SwordWaveComponent_SetAction((void *)p, 1, 1);
        p->update = IvyChild_UpdateAfterBob;
    }
}

void ActorPhase_OrbitParent(void);

void Ivy_BeginChildRandomDelay(struct IvyChildPulse *p)
{
    u32 v;
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    v = *(gRandomTable + gRandomIndex);
    p->orbitDelay = (v & 0x40) + 0x1e;
    p->orbitUpdate = ActorPhase_OrbitParent;
}

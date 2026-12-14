#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "global.h"
#include "engine/engine_globals.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/motion_track.h"
#include "engine/math/monster_particle_random.h"

// applies state 1 to one half (random when both are active otherwise the other half) then waits until the selected halves finish; sibling of the Vanarga

/* The two half tables lie in this order in .rodata (0824F788, 0824F790), the reverse of
   their readers' code: the file defines both before its functions. */
struct HalfOrder {
    u32 index[2];
};

static const struct HalfOrder sHalfOrder = {{0, 1}};

struct VanargandHalfChoices {
    u32 masks[2];
};

static const struct VanargandHalfChoices sHalfChoices = {{2, 1}};

static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    return *(u16 *)(gRandomIndex * 2 + RANDOM_TABLE_ADDR);
}

void Vanargand_SetPendingCue(void *, u16);

u32 PairedSceneActor_GetActiveMask(struct VanargandAttackPair *);

void Vanargand_RegrowHalf(struct VanargandPairAttack *p)
{
    u32 mask = 4;
    p->base.actionFlags |= mask;
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                struct VanargandHalfChoices choices;
                switch ((s32)PairedSceneActor_GetActiveMask(p->pair)) {
                    case 0:
                        choices = sHalfChoices;
                        PairedSceneActor_ApplyToSelectedHalves(
                            p->pair, choices.masks[(RandomValue() >> 4) & 1], 1);
                        break;
                    case 1:
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, 1);
                        break;
                    case 2:
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, 1);
                        break;
                }
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;
        case 1:
            p->base.actionFinished = 1;
            break;
    }
}

/* Vanargand_UpdateDescendTrack: starts the unmirrored animation, then runs two motion-track legs (origin heights 0x300 then 0x100) and on completion resets the part animation and flags the state finished (provisional name) */

void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);

void MotionTrack_Update(void *);

void Anim_SetFrameDurationScale(void *, u32);

static inline u8 complete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}

static inline void initialize(struct MotionTrack *track, const void *data, s16 x, s16 y, s16 z,
                              const struct MotionTrackVector *target, u32 mode,
                              struct MotionTrackVector *origin)
{
    s16 *q = &origin->x;
    *q = x;
    origin->y = y;
    origin->z = z;
    MotionTrack_Initialize(track, data, origin, target, mode);
}

void Vanargand_UpdateDescendTrack(struct VanargandPairAttack *p)
{
    void *animation = &p->head.animation;
    u32 mask = 4;
    struct MotionTrackVector first, second;
    p->base.actionFlags |= VANARGAND_FLAG_INVULNERABLE;
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 2, 1, 4);
        Anim_SetFrameDurationScale(animation, 0x20);
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                initialize(&p->track, &p->base.body.position, 0x400, 0x300, 0x400, 0, mask, &first);
                p->base.reactionTimer++;
            }
            MotionTrack_Update(&p->track);
            if (complete(p)) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                initialize(&p->track, &p->base.body.position, 0x400, 0x100, 0x400, 0, 2, &second);
                p->base.reactionTimer++;
            }
            MotionTrack_Update(&p->track);
            if (complete(p)) {
                struct VanargandDamagePart *part = &p->part;
                part->sprite.frame = 7;
                p->part.animation = 0;
                p->lowered = 1;
                p->base.actionFinished = 1;
                p->base.reactionPhase = 2;
                p->base.reactionTimer = 0;
            }
            break;
        case 2:
        default:
            break;
    }
}

s32 Callback_InvokeActor(void *, void *);

static inline s16 *vector(s16 *p, s16 x, s16 y, s16 z)
{
    s16 *q = p;
    *q = x;
    p[1] = y;
    p[2] = z;
    return p;
}

void Vanargand_UpdateMotionReturn(struct VanargandPairAttack *p)
{
    void *animation = &p->head.animation;
    u8 result;
    struct MotionTrackVector origin;
    Vanargand_SetPendingCue(p, 1);
    result = Callback_InvokeActor(p, p->base.actionTryUpdate);
    if (result)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = result;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 2, 1, 4);
        vector(&origin.x, 0x300, 0x200, 0x300);
        MotionTrack_Initialize(&p->track, &p->base.body.position, &origin, 0, 4);
    }
    MotionTrack_Update(&p->track);
    if (complete(p))
        p->base.actionFinished = 1;
}

void Sound_PlaySong(u32);

void Vanargand_UpdateLongHold(struct VanargandPairAttack *p)
{
    struct AnimSprite *animation = &p->head.animation;
    u32 mask = 0x40;
    u32 *flags = &p->base.actionFlags;
    u32 value;
    *flags |= mask;
    Vanargand_SetPendingCue(p, 1);
    value = p->base.actionTryUpdate(p);
    if (value)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 15, 2, 2);
        Anim_SetFrameDurationScale(animation, 0x100);
        Vanargand_SetOscillation(p, 1, 5);
        PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 0x13);
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
        Sound_PlaySong(0x591);
    }
    switch (p->base.reactionPhase) {
        case 0:
            value = 24;
            if (++p->base.reactionTimer > 24) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;
        case 1: {
            u32 flag = 0x04000000;
            *flags |= flag;
        }
            if (++p->base.reactionTimer > 240) {
                animation->playbackFlags &= ~2;
                p->base.reactionPhase = 2;
                p->base.reactionTimer = 0;
            }
            break;
        case 2:
            if (p->base.animationFinished) {
                p->base.reactionPhase = 3;
                p->base.reactionTimer = value;
                p->base.actionFinished = 1;
            }
            break;
    }
}

// confidence=low: runs a seven-phase attack sequence for the paired actors: cues, animates the pair, and spawns projectiles.

static inline struct ContactPosition *HalfPosition(struct VanargandAttackPair *pair, u32 index)
{
    u32 offset = index * sizeof(struct PairedSceneHalf);
    u32 halfwords = offset / sizeof(s16);
    struct VanargandAttackPair *base = (struct VanargandAttackPair *)((halfwords << 1) + (u32)pair);
    return &base->halves[0].sprite.position;
}

void Sprite_ApplyAnimation(void *, void *);

s32 VanargandProjectile_CreateWithSource(void *, void *, void *, void *, u32, u32, u32);

s32 VanargandProjectile_Create(void *, void *, void *, u32, u32, u32);

s32 sub_08249350(s32, s32);

static inline s32 SpanHalf(s32 sum)
{
    s32 value = (sum << 5) / 3 + 0x40;
    if (value >= 0)
        return value >> 1;
    return -(-value >> 1);
}

static inline u8 MotionComplete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}

static inline void SetPosition(s16 *origin, s32 x, s32 y, s32 z)
{
    s16 *q = origin;
    *q = x;
    origin[1] = y;
    origin[2] = z;
}

static inline s32 RandomOffsetValue(void)
{
    s32 value;
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    value = gRandomIndex * 2;
    value = *(u16 *)(value + RANDOM_TABLE_ADDR);
    return value;
}

static inline s32 RandomOffset(s32 base)
{
    s32 r = RandomOffsetValue() >> 3;
    s32 remainder = r % 8;
    return remainder + base;
}

static inline void SetPhasePointer(u8 *phase, u32 *timer, u32 value)
{
    *phase = value;
    *timer = 0;
}

static inline void SpawnPartProjectile(struct VanargandPairAttack *owner, struct ContactPosition *position,
                                       void *target, struct ContactPosition *source, u16 base,
                                       s32 sideOffset)
{
    const u16 *table = (const u16 *)RANDOM_TABLE_ADDR;
    u32 *cursor = &gRandomIndex;
    s32 r;
    s32 spread;
    s32 index;
    s32 negativeSpread;
    u32 sampleOffset;
    *cursor = (*cursor + 1) & 1023;
    PARTICLE_RANDOM_READ_SAMPLE(r, table, *cursor);
    r >>= 3;
    spread = (s16)r;
    if (spread < 0)
        spread += 31;
    spread >>= 5;
    spread <<= 5;
    spread = r - spread;
    spread -= 0x10;
    negativeSpread = -spread;
    spread = base - negativeSpread;
    *cursor = (*cursor + 1) & 1023;
    sampleOffset = *cursor * 2;
    r = *(u16 *)(sampleOffset + (u32)table);
    index = sub_08249350(r >> 3, 6);
    VanargandProjectile_CreateWithSource(owner->projectilePool, position, target, source, spread,
                                         sideOffset, index);
}

static inline void SpawnFreeProjectile(struct VanargandPairAttack *owner, struct ContactPosition *position,
                                       void *target, u16 base, s32 sideOffset)
{
    const u16 *table = (const u16 *)RANDOM_TABLE_ADDR;
    u32 *cursor = &gRandomIndex;
    s32 r;
    s32 spread;
    s32 index;
    s32 negativeSpread;
    u32 sampleOffset;
    *cursor = (*cursor + 1) & 1023;
    PARTICLE_RANDOM_READ_SAMPLE(r, table, *cursor);
    r >>= 3;
    spread = (s16)r;
    if (spread < 0)
        spread += 31;
    spread >>= 5;
    spread <<= 5;
    spread = r - spread;
    spread -= 0x10;
    negativeSpread = -spread;
    spread = base - negativeSpread;
    *cursor = (*cursor + 1) & 1023;
    sampleOffset = *cursor * 2;
    r = *(u16 *)(sampleOffset + (u32)table);
    index = sub_08249350(r >> 3, 6);
    VanargandProjectile_Create(owner->projectilePool, position, target, spread, sideOffset, index);
}

void Vanargand_UpdateSweepingProjectileAttack(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    u8 *object = (u8 *)&p->head.animation;
    struct VanargandDamagePart *part;
    u8 band;
    s32 mask;
    s32 level;
    u8 *sprite;
    s32 anim;
    u32 flags;

    s32 sideOffset;
    u8 result;

    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_NO_DAMAGE);
    Vanargand_SetPendingCue(p, 0);
    result = Callback_InvokeActor(p, p->base.actionTryUpdate);
    if (result)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->repeats = 0;
        PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 0x13);
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 2);
                VanargandPairAttack_EnterPhase(p, 1);
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                SceneActors_StartUnmirroredAnimation(p, object, object + 0x60, 8, 2, 0);
                p->base.reactionTimer++;
                part = &self->part;
                Anim_SetSequence(&self->part.sequence, part->sequenceResource, 0, 0, 0);
                self->part.animation = 1;
                part->sequenceId = 0;
            }
            if (p->base.animationFinished) {
                VanargandPairAttack_EnterPhase(p, 2);
            }
            break;
        case 2:
            VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_SHOW_CHARGE);
            if (p->base.reactionTimer <= 3)
                self->delay = 8;
            p->base.reactionTimer++;
            band = self->healthLevel;
            mask = 0x10;
            if (band > 1)
                mask = 8;
            if (p->base.reactionTimer & mask) {
                VanargandPairAttack_EnterPhase(p, 3);
            }
            break;
        case 3:
            VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_SHOW_CHARGE | VANARGAND_FLAG_BOB_STOPPED);
            if (p->base.reactionTimer == 0) {
                s16 backward[4];
                s16 origin[4];
                struct HalfOrder halves;
                s32 x;
                s32 y;
                s16 *span;
                u32 *halfIndex;
                struct VanargandPairAttack *poolOwner;

                SetPosition(backward, p->base.body.position.x - 0x100, p->base.body.position.y, p->base.body.position.z - 0x100);
                MotionTrack_Initialize(&self->track, &p->base.body.position,
                                       (const struct MotionTrackVector *)backward, 0, 1);
                SceneActors_StartUnmirroredAnimation(p, object, object + 0x60, 9, 2, 0);
                span = (s16 *)(object + 0x128);
                *(u32 *)origin = 0;
                x = origin[0];
                y = origin[1];
                span[0] = SpanHalf(x + y);
                span[1] = 0x40;
                span[2] = SpanHalf(-x + y);
                poolOwner = p;
                halves = sHalfOrder;
                if (p->healthLevel > 1)
                    sideOffset = RandomOffset(0x14);
                else
                    sideOffset = RandomOffset(0xC);
                if (ScenePair_CountPositiveCounters(poolOwner->pair) == 0)
                    sideOffset += 8;

                halfIndex = &halves.index[poolOwner->repeats & 1];
                if (poolOwner->pair->halves[(*halfIndex)].health > 0) {
                    void *target = p->base.playerPositions[0];
                    struct ContactPosition *source = HalfPosition(poolOwner->pair, *halfIndex);
                    SpawnPartProjectile(poolOwner, &p->base.body.position, target, source,
                                        p->base.playerBearings[0], sideOffset);
                } else {
                    u32 alternate = halves.index[(poolOwner->repeats + 1) & 1];
                    if (poolOwner->pair->halves[alternate].health > 0) {
                        void *target = p->base.playerPositions[0];
                        struct ContactPosition *source = HalfPosition(poolOwner->pair, alternate);
                        SpawnPartProjectile(poolOwner, &p->base.body.position, target, source,
                                            p->base.playerBearings[0], sideOffset);
                    } else {
                        void *target = p->base.playerPositions[0];
                        SpawnFreeProjectile(poolOwner, &p->base.body.position, target, p->base.playerBearings[0],
                                            sideOffset);
                    }
                }
                Sound_PlaySong(0x583);
                p->base.reactionTimer++;
            }
            level = p->base.playerBearings[0];
            sprite = object + 0xA8;

            if (level <= 0x10)
                anim = 0x17;
            else if (level <= 0x2F)
                anim = 0x18;
            else if (level <= 0x40)
                anim = 0x19;
            else {
                anim = 0x16;
                if (level <= 0x9F)
                    anim = 0x1A;
            }
            Sprite_ApplyAnimation(sprite, sprite + 0x2C);
            *(u16 *)(sprite + 0x10) = anim;
            MotionTrack_Update(&self->track);
            p->base.reactionTimer++;
            if (MotionComplete(self)) {
                s16 *repeats = &self->repeats;
                ++*repeats;
                SetPhasePointer(&p->base.reactionPhase, &p->base.reactionTimer, 4);
            }
            break;
        case 4:
            VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_SHOW_CHARGE | VANARGAND_FLAG_BOB_STOPPED);
            if (p->base.reactionTimer == 0) {
                struct ContactPosition forward;
                SetPosition((s16 *)&forward, p->base.body.position.x + 0x100, p->base.body.position.y,
                            p->base.body.position.z + 0x100);
                if (self->healthLevel > 1)
                    MotionTrack_Initialize(&self->track, &p->base.body.position,
                                           (const struct MotionTrackVector *)&forward, 0, 2);
                else
                    MotionTrack_Initialize(&self->track, &p->base.body.position,
                                           (const struct MotionTrackVector *)&forward, 0, 4);
                p->base.reactionTimer++;
            }
            MotionTrack_Update(&self->track);
            if (MotionComplete(self)) {
                if (self->repeats > 3) {
                    VanargandPairAttack_EnterPhase(p, 5);
                } else {
                    VanargandPairAttack_EnterPhase(p, 2);
                }
            }
            break;
        case 5:
            if (p->base.reactionTimer == 0) {
                SceneActors_StartUnmirroredAnimation(p, object, object + 0x60, 8, 2, 2);
                p->base.reactionTimer++;
                part = &self->part;
                flags = 4;
                Anim_SetSequence(&self->part.sequence, part->sequenceResource, 0, 0, flags);
                self->part.animation = 1;
                part->sequenceId = 0;
            }
            if (p->base.animationFinished) {
                VanargandPairAttack_EnterPhase(p, 6);
            }
            break;
        case 6:
            p->base.actionFinished = 1;
            break;
    }
}

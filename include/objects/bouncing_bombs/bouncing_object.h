#ifndef GUARD_BOUNCING_OBJECT_H
#define GUARD_BOUNCING_OBJECT_H
#include "engine/video/display_sequence_inline.h"
#include "scene/collision/contact_swarm.h"
#include "engine/ram.h"
#include "engine/task.h"
/* Separate twelve-slot family; not the preceding anchored-particle pool. */
struct BouncingObject {
    struct ContactSwarmSprite sprite;
    struct DisplaySequenceState sequence;
    struct ContactCollider bodyCollider, removalCollider;
    u8 registration[0x40];
    struct ContactPosition velocity, origin;
    u16 flags;
    u8 state;
    s8 index;
    u8 enter, collisionDelay;
    u16 timer, mapCell, spawnParameterA, spawnParameterB;
    u8 animationDelay, animation;
    u32 colliderConfig;
    u16 initialTimer, stateFrame;
};
struct BouncingPool {
    struct Task task;
    u8 graphics[0x1C];
    void *sequenceResource;
    struct BouncingObject slots[12];
    u32 used, stopping;
};
struct BouncingContact {
    u8 unknown0[0xC];
    struct ContactPosition position;
    u8 unknown14[0x38 - 0x14];
    u32 flags;
};
/* The spawn-time sequence step: the frame and first flip go through the object, the second
 * flip through the caller's second view of the same sprite. */
static inline u32 BouncingBomb_StepSequence(struct BouncingObject *object,
                                              struct ContactSwarmSprite *second,
                                              struct DisplaySequenceState *state, u32 firstFlipMask)
{
    const u16 *command = state->commands + state->index;
    u32 ended;
    object->sprite.frame = *command >> 6;
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = firstFlipMask;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            object->sprite.flags |= 4;
        else
            object->sprite.flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            second->flags |= 8;
        else
            second->flags &= ~8;
    }
    if (++state->elapsed >= state->duration) {
        state->elapsed = 0;
        if (state->flags & 4) {
            if (state->index == 0) {
                if (state->flags & 8)
                    state->elapsed = state->duration;
                else
                    state->index = state->frameCount - 1;
                ended = 1;
            } else {
                state->index--;
                ended = 0;
            }
        } else {
            if (++state->index >= state->frameCount) {
                if (state->flags & 8) {
                    state->elapsed = state->duration;
                    state->index = state->frameCount - 1;
                } else {
                    state->index = 0;
                }
                ended = 1;
            } else {
                ended = 0;
            }
        }
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 15);
        state->duration = (state->frameWeight * (s32)state->speed) >> 6;
        if (state->duration == 0)
            state->duration = 1;
    } else {
        ended = 0;
    }
    return ended;
}
extern const u8 gBouncingObjectBlinkDelays[4];
typedef void (*BouncingObjectCallback)(struct BouncingPool *, struct BouncingObject *);
extern BouncingObjectCallback const gBouncingObjectStateCallbacks[3];
extern u32 gUnk_02000560;
struct BouncingPool *BouncingBomb_EnsurePool(void);
void Shadow_Initialize(void *, struct ContactPosition *, s32);
void BouncingBomb_InitializeColliders(struct BouncingObject *, s16, s16);
void Shadow_Destroy(void *);
/* 0x0200014C */
extern struct BouncingPool *gBouncingPool;
struct BouncingObject *BouncingBomb_Allocate(struct BouncingPool *);
struct BouncingObject *BouncingBomb_Spawn(struct ContactPosition *source,
                                          struct ContactPosition *delta,
                                          struct ContactPosition *target, u32 shot, u32 category,
                                          u32 strength, u32 id);
void BouncingBomb_ApplyContactImpulse(struct BouncingContact *, struct BouncingContact *,
                                        struct BouncingObject *);
void BouncingBomb_HandleTimerContact(struct BouncingContact *, void *, struct BouncingObject *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
s32 Math_Atan2(s32, s32);

static inline void BouncingBomb_ReleaseSlot(struct BouncingObject *object)
{
    s8 *index;
    {
        struct BouncingPool *pool = gBouncingPool;
        s32 id;
        u32 *used;
        index = &object->index;
        id = *index;
        used = &pool->used;
        *used &= ~(1U << id);
    }
    object->state = 0;
    Sprite_Remove(object);
    Shadow_Destroy(object->registration);
    Collider_Remove(&object->removalCollider);
    *(u8 *)index = 255;
    object->flags = 0;
    object->timer = 0;
}

#endif

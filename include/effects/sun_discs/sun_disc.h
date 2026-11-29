#ifndef GUARD_SUN_DISC_H
#define GUARD_SUN_DISC_H

#include "global.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/collision/contact_position.h"

struct SunDiscVec {
    u16 x, y, z, pad;
};
struct SunDiscDelta {
    s16 x, y, z, pad;
};
struct SunDiscSprite {
    u32 flags;
    u8 active, unknown5, unknown6, priority;
    s8 scaleX, scaleY;
    u8 padA[2];
    void *graphics;
    u16 frame;
    u8 pad12[0xA];
    struct ContactPosition position;
    u8 pad24[8];
    struct DisplaySequenceState sequence;
    u8 pad3C[0xC];
    struct ContactPosition projected;
    u8 pad50[0x34];
    struct ContactPosition target;
    struct ContactPosition velocity;
    struct ContactPosition colliderPosition;
    u8 collider[0x54];
    u16 fallFlags; /* bit 0: close enough to the target to start falling */
    u8 state;
    s8 slot;
    u16 unknownF4, age;
    u8 resetPending, timer;
    u8 unknownFA[2];
};

struct SunDiscPool {
    u8 task[0x18];
    u8 graphics[0x1C];
    void *sequenceResource;
    u32 used;
    struct SunDiscSprite sprites[12];
    u32 suspended;
};

typedef char SunDiscSpriteSizeCheck[sizeof(struct SunDiscSprite) == 0xFC ? 1 : -1];
typedef char SunDiscTaskSizeCheck[sizeof(struct SunDiscPool) == 0xC10 ? 1 : -1];

static inline void SunDisc_AddVectors(struct ContactPosition *out, struct ContactPosition *a,
                                      struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

/* Apply the current frame and flips, then advance the stored playback state.
 * The duration calculation uses the newly selected command's low four bits. */
static inline void SunDisc_StepAnimation(struct SunDiscSprite *owner,
                                         struct DisplaySequenceState *state,
                                         struct SunDiscSprite *sprite)
{
    const u16 *command;
    {
        u32 offset = DisplaySequence_GetIndex(state) << 1;
        const u16 *table;
        table = state->commands;
        command = (const u16 *)((u32)table + offset);
    }
    owner->frame = *command >> 6;
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 1;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 4;
        else
            owner->flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }
    if (++state->elapsed >= state->duration) {
        state->elapsed = 0;
        if (state->flags & 4) {
            if (state->index == 0) {
                if (state->flags & 8)
                    state->elapsed = state->duration;
                else
                    state->index = state->frameCount - 1;
            } else {
                state->index--;
            }
        } else {
            if (++state->index >= state->frameCount) {
                if (state->flags & 8) {
                    state->elapsed = state->duration;
                    state->index = state->frameCount - 1;
                } else {
                    state->index = 0;
                }
            }
        }
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 15);
        state->duration = (state->frameWeight * (s32)state->speed) >> 6;
        if (state->duration == 0)
            state->duration = 1;
    }
}

#endif

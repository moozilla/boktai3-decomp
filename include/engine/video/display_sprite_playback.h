#ifndef GUARD_DISPLAY_SPRITE_PLAYBACK_H
#define GUARD_DISPLAY_SPRITE_PLAYBACK_H

#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/display_sequence_inline.h"

/* Auxiliary displays also report completion of a forward or reverse cycle. */
// confidence=low: auxiliary sprite and motion field names are tentative.
static inline u32 PlayerCue_AdvanceCommand(struct ContactSwarmSprite *owner,
                                           struct DisplaySequenceState *state, const u16 *command)
{
    u32 ended;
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
            owner->flags |= 8;
        else
            owner->flags &= ~8;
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

static inline u32 PlayerCue_StepSequenceEnded(struct ContactSwarmSprite *owner,
                                              struct DisplaySequenceState *state)
{
    const u16 *command = state->commands + DisplaySequence_GetIndex(state);
    return PlayerCue_AdvanceCommand(owner, state, command);
}

#endif

#ifndef GUARD_OTENKO_COMMAND_SOUND_H
#define GUARD_OTENKO_COMMAND_SOUND_H

#include "engine/engine.h"
#include "npc/otenko/otenko_actor.h"

enum { OTENKO_COMMAND_SUPPRESS_ENTRY_SOUND = 1 << 1 };

/* Some commands consume the suppression flag even when no sound plays. */
static inline void Otenko_PlayCommandSound(struct OtenkoActor *npc, u16 song, u16 suppressFlag,
                                          bool32 consumeIfSuppressed)
{
    if (!(npc->commandFlags & suppressFlag))
        Sound_PlaySong(song);
    else if (!consumeIfSuppressed)
        return;
    npc->commandFlags &= ~suppressFlag;
}

#endif

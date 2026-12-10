#ifndef STORY_CHARACTER_ENTRY_ANIMATION_H
#define STORY_CHARACTER_ENTRY_ANIMATION_H

#include "engine/engine.h"

struct SceneActor;

struct StoryCharacterPlaybackFlags {
    u8 sequence;
    u16 keyframe;
};

static inline void StoryCharacter_PlayEntryOnce(struct SceneActor *actor, int entry,
                                                struct StoryCharacterPlaybackFlags flags)
{
    Actor_PlayAnimationEntry(actor, entry, 2, flags.sequence, flags.keyframe);
}

#endif

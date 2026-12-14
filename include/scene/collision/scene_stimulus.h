#ifndef GUARD_SCENE_STIMULUS_H
#define GUARD_SCENE_STIMULUS_H

#include "global.h"
#include "engine/task.h"

struct SceneStimulus {
    s16 x, y, z;
    u8 unk06[2];
    u16 id; /* 0xFFFF sentinel; signed interpretation in posting/overlap tests */
    u16 range, flags, tag;
};

struct SceneStimulusState {
    struct Task task; /* SceneStimulus_CreateFromScript: Task_Create(5, 0xD8) */
    struct SceneStimulus stimuli[8];
    s32 ids[16]; /* exclusion-region ids */
};

/* 0x030025FC */
extern struct SceneStimulusState *gSceneStimulusState;

#endif

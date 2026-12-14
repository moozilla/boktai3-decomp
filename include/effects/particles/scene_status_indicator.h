#ifndef GUARD_SCENE_STATUS_INDICATOR_H
#define GUARD_SCENE_STATUS_INDICATOR_H

#include "global.h"
#include "engine/math/scene_vec.h"
#include "engine/task.h"

struct SceneStatusIndicatorPosition {
    u32 words[2];
};

struct SceneStatusIndicator {
    u32 flags;
    u8 unknown04[11];
    u8 mode;
    u8 unknown10[8];
    union {
        struct ContactPosition vector;
        struct SceneStatusIndicatorPosition packed;
        u32 words[2];
    } position;
    u8 unknown20[8];
    u16 state;
    u8 active;
    s8 slotIndex;
    u16 reset;
    u16 blinkTimer;
};

struct SceneStatusIndicatorManager {
    struct Task task;
    void *resource;
    struct SceneStatusIndicator entries[12];
    u32 allocated;
};

#endif

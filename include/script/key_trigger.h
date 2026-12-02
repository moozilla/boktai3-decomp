#ifndef GUARD_SCRIPT_KEY_TRIGGER_H
#define GUARD_SCRIPT_KEY_TRIGGER_H

#include "global.h"

enum {
    KEY_TRIGGER_ENABLED = 1,
    KEY_TRIGGER_IGNORE_PAUSE = 2,
    KEY_TRIGGER_PAUSE_MASK = 7
};

struct KeyTriggerArguments {
    u16 count;
    s32 *values;
    s32 buf[8];
};
struct KeyTrigger {
    u8 pad0[0x18];
    u32 channel;
    void *script1;
    void *script2;
    u16 keys;
    u16 flags;
    struct KeyTriggerArguments args;
};

#endif

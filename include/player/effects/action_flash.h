#ifndef GUARD_ACTION_FLASH_H
#define GUARD_ACTION_FLASH_H

#include "effects/bursts/radial_burst.h"

struct ActionFlashOwner {
    u8 unknown0[0x1C];
    u32 state;
};

struct ActionFlash {
    struct Task task;
    u8 variant, pending;
    union {
        struct {
            u8 stopFlags, stopped;
        } __attribute__((packed)) fields;
        u16 raw;
    } __attribute__((packed, aligned(2))) stop;
    struct ActionFlashOwner *owner;
    u8 unknown20[0x90];
    u8 orbitActive, suppressCleanup;
    u8 unknownB2[0xE];
    struct RadialBurstFade fade;
    struct RadialBurstEmitter emitter;
};


#endif

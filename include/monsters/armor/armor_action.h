#ifndef GUARD_ARMOR_ACTION_H
#define GUARD_ARMOR_ACTION_H

#include "global.h"

enum {
    ARMOR_CONTACT_CARDINAL_STEP = 0x40,
    ARMOR_CONTACT_FULL_TURN = 0x100,
    ARMOR_CONTACT_REVERSE_FACING_BIAS = 0xA0,
};

struct ArmorActionController {
    u8 unk0[0xB3D];
    u8 phase;
    u8 phaseTimer;
    u8 unkB3F;
    u8 actionState;
    u8 unkB41[0xB58 - 0xB41];
    u8 parts[0x1120 - 0xB58];
};

#endif

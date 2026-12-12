#ifndef GUARD_SCENE_CONSUMABLE_DEFINITION_H
#define GUARD_SCENE_CONSUMABLE_DEFINITION_H

#include "global.h"

enum ConsumableId {
    CONSUMABLE_WARP_LEAF = 0x1A,
    CONSUMABLE_TAROT_EMPRESS = 0x21,
    CONSUMABLE_TAROT_WHEEL_OF_FORTUNE = 0x23,
    CONSUMABLE_TAROT_MOON = 0x24,
    CONSUMABLE_TAROT_JUDGMENT = 0x26
};

struct SceneConsumableEffect {
    u8 kind, amount;
} __attribute__((packed));

struct SceneValueConsumableDefinition {
    u8 unknown0;
    struct SceneConsumableEffect effects[2];
    u8 unknown5[3];
    s16 baseValue;
    u8 unknownA[2], slot, unknownD[3];
};

#endif

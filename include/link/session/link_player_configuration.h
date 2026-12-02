#ifndef GUARD_LINK_PLAYER_CONFIGURATION_H
#define GUARD_LINK_PLAYER_CONFIGURATION_H

#include "global.h"

struct PlayerActionConfig {
    u8 kind, unknown1, unknown2, duration;
    u8 unknown4[0x1C];
};

struct LinkPlayerConfiguration {
    u8 unknown0[0x14];
    u16 catalogOption;
    u8 unknown16[6];
    struct PlayerActionConfig preparedAction;
    u8 unknown3C;
    u8 statSlot;
    u8 abilityId;
    u8 unknown3F[5];
};

typedef char LinkPlayerConfigurationSizeCheck[sizeof(struct LinkPlayerConfiguration) == 68 ? 1 : -1];

#endif

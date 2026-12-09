#ifndef GUARD_PLAYER_ATTACK_WEAPON_CUE_H
#define GUARD_PLAYER_ATTACK_WEAPON_CUE_H

#include "global.h"

struct WeaponCuePhase {
    u8 kind, forced;
    u16 unknown2;
    u16 delay, speed, unknown8, releaseDuration;
};
struct WeaponCueRecord {
    u16 speed, unknown2;
    struct WeaponCuePhase phases[5];
};
extern const struct WeaponCueRecord gWeaponCueRecords[];

#endif

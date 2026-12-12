#ifndef GUARD_PLAYER_APPEARANCE_PLAYER_VISUALS_H
#define GUARD_PLAYER_APPEARANCE_PLAYER_VISUALS_H
#include "engine/engine.h"
#include "player/player.h"
#include "ui/widgets/scene_input_compare.h"
struct PlayerModifierTarget {
    u8 unknown0[0x38];
    u32 flags;
};
enum { PLAYER_CAPTURE_FALLBACK_PALETTE_BANK = 0x2A };

#endif

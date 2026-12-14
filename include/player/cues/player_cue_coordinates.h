#ifndef GUARD_PLAYER_CUE_COORDINATES_H
#define GUARD_PLAYER_CUE_COORDINATES_H

#include "scene/collision/contact_position.h"
#include "engine/math/scene_vec.h"
#include "effects/projectiles/contact_swarm_sprite.h"

/* Word-aligned coordinate records used by cue effects and bulk copies. */
struct PlayerCueCoordinates {
    u8 unknown0[0x30];
    struct ContactPosition position;
    struct ContactPosition velocity;
    u8 unknown40[0x6C];
    struct ContactPosition previousPosition;
    u8 unknownB4[0x58];
    struct ContactPosition alternatePosition;
    u8 unknown114[0x38];
    struct ContactSwarmSprite secondarySprite;
    u8 unknown178[0x418];
    struct ContactPosition destination;
    u8 unknown598[0x4F4];
    struct ContactPosition movementStart, movementDestination;
};

#define PlayerCue_Coordinates(player) ((struct PlayerCueCoordinates *)(player))

typedef char PlayerCueCoordinatesSizeCheck[(sizeof(struct PlayerCueCoordinates) == 0xA9C) ? 1 : -1];

#endif

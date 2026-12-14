#ifndef GUARD_VANARGAND_CAPTURE_POSITION_H
#define GUARD_VANARGAND_CAPTURE_POSITION_H

#include "engine/math/scene_vec.h"
#include "player/player.h"
#include "player/player_slot_status.h"

s32 Player_BeginPositionRequest(struct Player *player, struct ContactPosition *position,
                                struct ContactPosition *target, s32 animationOffset, s32 side,
                                s32 parameter, s32 immediate, s32 request, u32 option);

// Returns whether the position request was issued.
static inline bool32 Vanargand_TryCapturePlayer(struct Player *player,
                                                struct ContactPosition *position, s32 side,
                                                bool32 immediate, u32 contactOption)
{
    if (Player_ReadStatusBits(&player->statusFlags, 0x40000))
        return FALSE;
    Player_BeginPositionRequest(player, position, 0, 0, side, 0, immediate, 0, contactOption);
    return TRUE;
}

#endif

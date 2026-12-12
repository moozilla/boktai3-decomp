#ifndef GUARD_PLAYER_STATUS_FLAGS_H
#define GUARD_PLAYER_STATUS_FLAGS_H

#include "player/player.h"

static inline void Player_AddStatusFlags(struct Player *player, u32 mask)
{
    player->statusFlags |= mask;
}

static inline u32 Player_IsActiveInSceneMode(const struct Player *player, u32 mode)
{
    u16 active;
    if (!player)
        return 0;
    active = player->active;
    return active && player->sceneMode == mode;
}

#endif

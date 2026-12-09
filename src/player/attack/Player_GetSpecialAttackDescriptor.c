#include "global.h"
#include "player/player.h"

extern struct PlayerIndexedAction gSpecialAttackEntries[];

struct PlayerIndexedAction *Player_GetSpecialAttackDescriptor(s32 action)
{
    s32 index = action - 1;

    return &gSpecialAttackEntries[index];
}

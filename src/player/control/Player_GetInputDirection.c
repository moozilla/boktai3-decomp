#include "global.h"
#include "player/player.h"

static const s16 sPlayerInputDirections[] = {-1, 0, 4, -1, 6,  7,  5,  -1,
                                             2,  1, 3, -1, -1, -1, -1, -1};

static inline u16 MaskKeys(u16 keys, u16 mask)
{
    return keys & mask;
}

s32 Player_GetInputDirection(struct Player *p)
{
    u32 right;
    s32 keys = *p->inputKeys;
    s16 direction = MaskKeys(keys, 0x40) != 0;
    if (keys & 0x80)
        direction |= 2;
    if (keys & 0x20)
        direction |= 4;
    right = 0x10;
    right &= keys;
    if (right)
        direction |= 8;
    return sPlayerInputDirections[direction];
}

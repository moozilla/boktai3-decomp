#include "global.h"
#include "player/player.h"

s32 Div(s32, s32);
static inline s32 HasFlag(struct Player *p, u32 mask)
{
    u32 offset;
    u32 *flags;
    if (!p)
        return 0;
    offset = (u32) & ((struct Player *)0)->actionFlags;
    flags = (void *)((u8 *)p + offset);
    {
        u32 bits = mask;
        return *flags & bits;
    }
}

void Player_AddTranceCharge(struct Player *p, s32 amount)
{
    if (p->kind == PLAYER_KIND_CONTROLLED && p->actionMode == PLAYER_MODE_NORMAL) {
        if (!(HasFlag(p, 0x2000) && HasFlag(p, 0x4000))) {
            if (HasFlag(p, 0x2000))
                amount *= 2;
            else if (HasFlag(p, 0x4000))
                amount = Div(amount, 2);
        }
        p->tranceCharge += amount;
        if (p->tranceCharge > 999)
            p->tranceCharge = 1000;
    }
}
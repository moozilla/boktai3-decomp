#include "global.h"
#include "player/player.h"
u32 Player_GetTetherMode(struct Player *s)
{
    s8 *action = &s->actionRequest.kind;
    if (*action < 0)
        return s->state;
    if (((u8 *)action)[1] == 0)
        return s->state;
    if (s->state > 1)
        return s->state;
    return s->state;
}

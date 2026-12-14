#include "global.h"
#include "player/player.h"

s32 ActorSequence_Begin(struct Player *, u32, u32);

s32 Player_EndState25(struct Player *p)
{
    if (p->kind != 1 || p->state != 0x19)
        return -1;
    return ActorSequence_Begin(p, 0, 0);
}

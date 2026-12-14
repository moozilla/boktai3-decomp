#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"

void Player_EmitQueuedEffects(struct Player *);
void ActorSequence_Begin(struct Player *, u32, u32);

void Player_InitState25(struct Player *p)
{
    Player_SetStatusBits(&p->statusFlags, 0x1000);
    p->modeChangePending = 0;
    p->heading = 0;
    Player_EmitQueuedEffects(p);
    p->collider.flags |= 4;
    p->directionFrame = 0;
    p->positionResetValue = 0;
    ActorSequence_Begin(p, 0x19, 0);
}

#include "global.h"
#include "player/player.h"

void Player_SetState(struct Player *, u32, u32);
void Callback_InvokeActor(struct Player *, void *);

void Player_RunConfiguredActionHandler(struct Player *p)
{
    if (p->state != 3)
        Player_SetState(p, 3, 0);
    Callback_InvokeActor(p, p->actionCallback);
}

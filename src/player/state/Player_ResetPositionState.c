#include "global.h"
#include "player/player.h"
#include "engine/ram.h"
#include "player/player_slot_status.h"
void Player_EnterState(struct Player *, s32, s32);
void Player_AddControlFlags(struct Player *, s32);
s32 Player_ResetPositionState(struct Player *p, struct ContactPosition *position)
{
    if (p->kind != PLAYER_KIND_CONTROLLED || Player_ReadStatusBits(&p->statusFlags, 0x40000))
        return 0;
    if (p->state != 0x1A)
        Player_EnterState(p, 0x1A, 0);
    p->body.position = *position;
    Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
    p->collider.flags |= 4;
    p->directionFrame = 0;
    p->contactSpecial = 0;
    p->positionResetTimer = 0;
    p->positionResetCounter = 0;
    p->positionResetState = 0;
    p->pendingDamage = 0;
    gPlayerGrabTarget = NULL;
    gPlayerGrabReleasePending = 0;
    return 1;
}

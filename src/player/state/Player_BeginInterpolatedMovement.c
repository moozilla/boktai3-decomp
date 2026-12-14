#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"
void Player_InitState25(struct Player *);
s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
s32 PlayerContact_ApplySyntheticContact(struct Player *, s32, u32, u32, u32, u32);
s32 Player_BeginInterpolatedMovement(struct Player *p, struct ContactPosition *destination,
                                     s32 duration, struct ContactPosition *target, u32 unused,
                                     s32 request, u32 option)
{
    s32 result;
    if (p->kind != PLAYER_KIND_CONTROLLED || Player_ReadStatusBits(&p->statusFlags, 0x40000))
        return -1;
    if (p->state != 0x18)
        Player_InitState25(p);
    p->movementDestination = *destination;
    p->movementDuration = duration;
    p->movementStart = p->body.position;
    AnimSprite_Show(&p->animation);
    Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x31), 0x40, 1);
    p->actionEighteenParameter = 500;
    p->movementRequestScale = 0x40;
    if (request > 0) {
        result = PlayerContact_ApplySyntheticContact(p, request, 0, 0, 0, option);
        if (!p->body.mode && target)
            p->movementRequestTarget = *target;
        return result;
    }
    return 0;
}

#include "global.h"
#include "scene/collision/contact_collider.h"
#include "player/player_slot_status.h"
#include "player/player.h"
#include "scene/collision/contact_actor.h"
#include "system/game_state/game_state.h"
s32 Div(s32, s32);
void PlayerContact_ApplyResponse(struct Player *, struct ContactCollider *,
                                 struct ContactCollider *);
void Player_AddTranceCharge(struct Player *, s32);
void PlayerCue_InitCollider(struct Player *);
void PlayerContact_ApplyStatReward(struct ContactCollider *a, struct ContactCollider *b,
                                   struct Player *p)
{
    s32 value, gain;
    if (p->kind != PLAYER_KIND_CONTROLLED)
        return;
    if (ContactCollider_TestFlags(a, 0x200)) {
        if (!(b->responseFlags & 1))
            return;
        b->responseFlags &= ~1;
    }
    if (ContactCollider_TestFlags(a, 0x400)) {
        if (b->responseFlags & 2)
            return;
        b->responseFlags |= 2;
    }
    PlayerContact_ApplyResponse(p, a, b);
    if (!(a->statRewardFlags & 0x400000)) {
        value = Div(b->cost << 8, p->maxLife) * 50;
        if (value >= 0)
            gain = value >> 8;
        else
            gain = -(-value >> 8);
        Player_AddTranceCharge(p, gain);
        if (p->actionMode == PLAYER_MODE_DARK_TRANCE)
            gGameState->unk600 += 12;
    }
    if (p && Player_ReadStatusBits(&p->statBonusFlags, 0x4000000))
        PlayerCue_InitCollider(p);
}

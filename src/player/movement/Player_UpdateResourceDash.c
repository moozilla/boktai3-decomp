#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
#include "player/player_slot_status.h"
// confidence=low: spends shared resource to enter a timed fast movement phase.
s32 Player_ConsumeStateEntry(struct Player *);
s32 Player_CanSpendSharedResource(struct Player *, s32);
void Sound_PlaySong(u32);
s32 Div(s32, s32);
void Player_SetActionPhase(struct Player *, u8);
void ActorSequence_Begin(struct Player *, s32, s32);
s32 Player_GetSmoothedDirection(struct Player *);
void Player_SetDirectionalVelocity(struct Player *, s32);
void Player_EmitMovementEffects(struct Player *, s32);
void Player_UpdateFacingSide(struct Player *);
s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
static inline u32 HasDashFlag(struct Player *p)
{
    if (!p)
        return 0;
    return Player_ReadStatusBits(&p->actionFlags, 0x20);
}
void Player_UpdateResourceDash(struct Player *p)
{
    if (Player_ConsumeStateEntry(p)) {
        if (Player_CanSpendSharedResource(p, 1) || HasDashFlag(p)) {
            Sound_PlaySong(0x392);
            if (HasDashFlag(p))
                p->dashSpeed = 26;
            else {
                s32 value = gGameState->sunLevel * 2 + 14;
                p->dashSpeed = value;
            }
            if (p->dashSpeed > 32)
                p->dashSpeed = 32;
            p->dashDuration = Div(512, p->dashSpeed);
            Player_SetActionPhase(p, 0);
        } else {
            Sound_PlaySong(0x192);
            Player_SetActionPhase(p, 1);
        }
    }
    switch (p->tetherPhase) {
        case 0:
            if (++p->tetherFrame >= p->dashDuration) {
                ActorSequence_Begin(p, 0, 0);
                break;
            }
            if (p->tetherFrame < p->dashDuration - 8) {
                p->actionEighteenParameter = 0x172;
                p->actionEighteenDuration = 32;
            }
            if ((s16)p->directionHistory[0] != -1 && p->cameraOffsetActive == 0)
                p->facing = Player_GetSmoothedDirection(p);
            Player_SetDirectionalVelocity(p, p->dashSpeed);
            Player_EmitMovementEffects(p, 1);
            Player_UpdateFacingSide(p);
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 1), 32, 1);
            break;
        case 1:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0), 64, 1);
            if (++p->tetherFrame > 7)
                ActorSequence_Begin(p, 0, 0);
            break;
    }
}

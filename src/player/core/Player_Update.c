#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
void PlayerCue_Dispatch(void *);
void Player_ResetStatus(void *);
void Player_RecordInputTicks(void *);
void Player_ApplySwordWear(void *);
void Player_UpdateColliderRefreshCountdown(void *);
s32 Player_ApplyFrameDamage(void *);
void Player_BeginDefeat(void *);
void Player_UpdateResetBlink(void *);
void PlayerContact_UpdateThresholdEvent(void *);
void Player_ClearDirectionHistory(void *);
void Player_ApplyLatchedActionMode(void *);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void SceneActor_UpdateVisualEffects(void *);
void Player_RefreshVitalsAndCollision(void *);
void Player_SaveStateSnapshot(void *);
void Trap_UpdateProbeContacts(void *);
s32 Player_Update(struct Player *p)
{
    PlayerCue_Dispatch(p);
    Player_ResetStatus(p);
    if (p->kind == PLAYER_KIND_CONTROLLED) {
        Player_RecordInputTicks(p);
        Player_ApplySwordWear(p);
        Player_UpdateColliderRefreshCountdown(p);
        if (gGameState->form != 2) {
            gPlayerCueTimer = 0;
            gPlayerActionPending = 0;
        }
        if (gPlayerActionPending) {
            if (gPlayerCueTimer)
                gPlayerCueTimer--;
            else
                gPlayerActionPending = 0;
        }
        if (Player_ApplyFrameDamage(p))
            Player_BeginDefeat(p);
        else if (p->state != 0x26) {
            Player_UpdateResetBlink(p);
            PlayerContact_UpdateThresholdEvent(p);
        }
    } else if (p->kind == PLAYER_KIND_SCRIPTED) {
        Player_ClearDirectionHistory(p);
        if (p->life == 0)
            p->life = 1;
        p->pendingDamage = 0;
        p->directionFrame = 0;
        {
            s32 value = p->positionResetValue;
            if (value > 0)
                p->positionResetValue = 0;
        }
    }
    Player_ApplyLatchedActionMode(p);
    if (p->actionRequestState) {
        Sound_PlaySong(0x393);
        p->actionRequestState = 0;
    }
    Callback_InvokeActor(p, p->updateCallback);
    SceneActor_UpdateVisualEffects(p);
    Player_RefreshVitalsAndCollision(p);
    p->positionResetRequested = 0;
    if (!p->body.mode)
        Player_SaveStateSnapshot(p);
    if (p->kind != PLAYER_KIND_DEFEATED) {
        p->trackedPosition = &p->body.position;
        Trap_UpdateProbeContacts(&p->trapProbeKind);
    }
    return 0;
}

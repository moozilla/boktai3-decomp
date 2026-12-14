#include "scene/collision/contact_swarm.h"
#include "player/player_status_flags.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "player/player_timed_cue.h"
#include "player/cutscene/player_cue_sequence.h"
// confidence=low: motion eleven toggles actionMode two with a secondary sprite animation.
u32 Player_ConsumeStateEntry(struct Player *);
void Player_SetPendingCallback(struct Player *, void (*)(struct Player *));
void Player_OnMotion11Exit(struct Player *);
void Player_AddControlFlags(struct Player *, s32);
void Player_SetActionPhase(struct Player *, u8);
s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
void ActorAttachment_Create(struct Player *, s32, struct ContactPosition *, s32, s32, s32);
void Player_EmitQueuedEffects(struct Player *);
void Player_NotifyActionCategories(struct Player *);
void Player_InitVisualResources(struct Player *);
void Player_UpdateFacingSide(struct Player *);
void Player_EnterState(struct Player *, s32, s32);
void PlayerCue_EnterStandUpdate(struct Player *);
void PlayerCue_AcknowledgePendingTrigger(struct Player *);
void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);
void Player_UpdateAlternateFormCue(struct Player *p)
{
    if (Player_ConsumeStateEntry(p)) {
        if (p->actionMode != PLAYER_MODE_SOL_TRANCE) {
            if (p->tranceCharge > 999 || (gEngineFlags & 0x1000) || p->kind == PLAYER_KIND_SCRIPTED)
                p->tranceTime = 4000;
            p->auxiliarySprite[0].sprite.position.y = 450 + (u16)gGameState->positionY;
            p->auxiliarySprite[0].sprite.position.pad = 1;
            p->unk432[0] = 2;
            p->unk432[1] = 1;
        } else {
            p->auxiliarySprite[0].sprite.position.y = (u16)gGameState->positionY + 220;
            p->auxiliarySprite[0].sprite.position.pad = 0;
            p->unk432[0] = 0;
            p->unk432[1] = 1;
        }
        if (p->tranceCharge > 999 && !(gEngineFlags & 0x1000) && p->kind != PLAYER_KIND_SCRIPTED) {
            p->actionEighteenParameter = 0x16E;
            p->actionEighteenDuration = 0;
            p->actionEighteenEnabled = 1;
        } else
            p->actionEighteenEnabled = 0;
        Sound_PlaySong(0x306);
        if (p->tranceCharge <= 999 && !(gEngineFlags & 0x1000) && p->kind != PLAYER_KIND_SCRIPTED)
            p->auxiliarySprite[0].sprite.flags |= 1;
        else {
            p->auxiliarySprite[0].sprite.flags &= ~1;
            Anim_SetSequence(&p->auxiliarySequence, p->auxiliaryResource, 21, 0, 0);
            p->auxiliarySequenceEnded = 0;
        }
        Player_SetPendingCallback(p, Player_OnMotion11Exit);
        p->actionCountdown = 0;
        p->formCueParameterA = 0;
        p->terrainRecoveryCounter = 0;
        p->formCueParameterB = 0;
    }
    if (gEngineFlags & 0x1000)
        Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
    Player_AddStatusFlags(p, 0x100000);
    p->tranceTime = 4000;
    if (p->auxiliarySequenceEnded)
        Anim_SetSequence(&p->auxiliarySequence, p->auxiliaryResource, 21, 0, 0);
    p->auxiliarySequenceEnded =
        PlayerCue_StepSequenceEnded(&p->auxiliarySprite[0].sprite, &p->auxiliarySequence);
    /* Anim_SetSequence records the active sequence ID at +0xA. */
    if (p->auxiliarySequence.sequenceId == 21) {
        if (p->auxiliarySprite[0].sprite.position.pad == 1)
            p->auxiliarySprite[0].sprite.position.y -= 10;
        else
            p->auxiliarySprite[0].sprite.position.y += 10;
    }
    if (p->auxiliarySprite[0].sprite.position.pad == 1) {
        if (p->auxiliarySprite[0].sprite.position.y < gGameState->positionY + 220)
            p->auxiliarySprite[0].sprite.position.y = gGameState->positionY + 220;
        p->auxiliarySprite[0].sprite.position.x = gGameState->positionX - 6;
        p->auxiliarySprite[0].sprite.position.z = gGameState->positionZ + 6;
    } else {
        p->auxiliarySprite[0].sprite.position.x = gGameState->positionX - 6;
        p->auxiliarySprite[0].sprite.position.z = gGameState->positionZ + 6;
    }
    switch (p->statePhase) {
        case 0: {
            struct ContactPosition v;
            p->facing = 4;
            p->heading = 4;
            p->side = 0;
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0), 64, 1);
            p->heading >>= 2;
            v.x = 0;
            v.y = 0;
            v.z = 15;
            if (p->actionEighteenEnabled || p->kind == PLAYER_KIND_SCRIPTED)
                ActorAttachment_Create(p, 0, &v, 50, 50, 1);
            else
                ActorAttachment_Create(p, 0, &v, 50, 50, 0);
            Sound_PlaySong(0x39B);
            Player_SetActionPhase(p, 1);
            break;
        }
        case 1:
            if (p->actionEighteenEnabled) {
                if ((p->actionEighteenDuration += 3) > 32)
                    p->actionEighteenDuration = 32;
            }
            p->effectOffsetZ = 15;
            if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 8), 64, 1)) {
                if (p->tranceCharge > 999 || (gEngineFlags & 0x1000) ||
                    p->kind == PLAYER_KIND_SCRIPTED || p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                    if (p->actionMode != PLAYER_MODE_SOL_TRANCE) {
                        Sound_PlaySong(0x4F3);
                        Player_EmitQueuedEffects(p);
                        Player_NotifyActionCategories(p);
                    }
                    Player_SetActionPhase(p, 2);
                } else
                    Player_SetActionPhase(p, 3);
            }
            break;
        case 2:
            if ((p->stateFrame & 7) < 7 - (p->stateFrame >> 2))
                Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 10), 64, 1);
            else if (p->actionMode != PLAYER_MODE_SOL_TRANCE)
                Player_SetAnimation(p, ActorVariant_GetTableValue(2, 10), 64, 1);
            else
                Player_SetAnimation(p, ActorVariant_GetTableValue(0, 10), 64, 1);
            if ((p->actionEighteenDuration += 3) > 32)
                p->actionEighteenDuration = 32;
            p->effectOffsetZ = 30;
            if (++p->stateFrame > 9) {
                if (p->actionMode != PLAYER_MODE_SOL_TRANCE) {
                    p->actionMode = 2;
                    Player_SetTimedCue(1, 1800);
                    ScreenTransition_SendCommand(0, 4, 31, 31, 20, 0x1FFF, 0);
                    gPlayerEffectPendingCount++;
                    p->tranceCharge = 0;
                } else
                    p->actionMode = 0;
                Player_InitVisualResources(p);
                p->savedSpriteResource = 0xFFFF;
                if (p->unk536 != 0x15 && p->unk536 != 0x31)
                    p->active = 0;
                Player_SetActionPhase(p, 4);
                p->auxiliarySprite[0].sprite.flags |= 1;
            }
            break;
        case 3:
            if (!p->stateFrame)
                Sound_PlaySong(0x192);
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 10), 64, 1);
            p->effectOffsetZ = 30;
            if (++p->stateFrame > 15)
                Player_SetActionPhase(p, 4);
            gPlayerEffectPendingCount = 0;
            break;
        case 4:
            p->effectOffsetZ = 15;
            p->stateFrame++;
            if (p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                p->formCueParameterA = 6;
                p->formCueParameterB = 18;
                Anim_SetKeyframes(&p->animation, p->animationData, 0x1AB, 1, 0);
                Anim_Step(&p->animation, p->animationData);
            } else {
                if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 11), 64, 1)) {
                    Player_UpdateFacingSide(p);
                    if (p->kind != PLAYER_KIND_SCRIPTED) {
                        Player_EnterState(p, 0, 0);
                    } else {
                        p->modeChangePending = 1;
                        if (p->actionMode == PLAYER_MODE_SOL_TRANCE)
                            p->pendingActionMode = 2;
                        else
                            p->pendingActionMode = 0;
                        Player_UpdateFacingSide(p);
                        PlayerCue_EnterStandUpdate(p);
                        p->pendingAnimationTrigger = 1;
                    }
                    break;
                }
            }
            gPlayerEffectPendingCount = 0;
            Player_InitVisualResources(p);
            p->savedSpriteResource = 0xFFFF;
            p->actionEighteenDuration = 0;
            if (++p->stateFrame > 29) {
                Player_UpdateFacingSide(p);
                if (p->kind != PLAYER_KIND_SCRIPTED)
                    Player_EnterState(p, 0, 0);
                else {
                    p->modeChangePending = 1;
                    if (p->actionMode == PLAYER_MODE_SOL_TRANCE)
                        p->pendingActionMode = 2;
                    else
                        p->pendingActionMode = 0;
                    Player_UpdateFacingSide(p);
                    PlayerCue_EnterStandUpdate(p);
                    p->pendingAnimationTrigger = 1;
                }
                if (p->scriptedCueResult == 2)
                    PlayerCue_AcknowledgePendingTrigger(p);
            }
            break;
    }
}

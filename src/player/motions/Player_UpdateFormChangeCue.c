#include "global.h"
#include "player/slots.h"
#include "player/player_status_flags.h"
#include "engine/engine_globals.h"
// confidence=low: motion ten toggles actionMode between zero and one and refreshes equipment.
u32 Player_ConsumeStateEntry(struct Player *);
void Player_SetPendingCallback(struct Player *, void (*)(struct Player *));
void Player_OnMotion10Exit(struct Player *);
void Player_AddControlFlags(struct Player *, s32);
void Player_SetActionPhase(struct Player *, u8);
s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
void Sound_PlaySong(u32);
void ActorAttachment_Create(struct Player *, s32, struct ContactPosition *, s32, s32, s32);
void Player_EmitQueuedEffects(struct Player *);
void Player_NotifyActionCategories(struct Player *);
void Anim_SetKeyframes(void *, void *, s32, s32, s32);
void Anim_Step(void *, void *);
void Player_InitVisualResources(struct Player *);
void Player_UpdateFacingSide(struct Player *);
void Player_EnterState(struct Player *, s32, s32);
void PlayerCue_EnterStandUpdate(struct Player *);
static inline u32 TestModeFlags(u32 mask)
{
    return gPlayerSlotStatus[0] & mask;
}
void Player_UpdateFormChangeCue(struct Player *p)
{
    if (Player_ConsumeStateEntry(p)) {
        if (p->tranceCharge > 999 || (gEngineFlags & 0x1000) || p->kind == PLAYER_KIND_SCRIPTED) {
            p->actionEighteenParameter = 0x16F;
            p->actionEighteenDuration = 0;
            p->actionEighteenEnabled = 1;
        } else
            p->actionEighteenEnabled = 0;
        Sound_PlaySong(0x306);
        if (p->actionMode != PLAYER_MODE_DARK_TRANCE) {
            if (p->tranceCharge > 999 || (gEngineFlags & 0x1000) ||
                p->kind == PLAYER_KIND_SCRIPTED) {
                p->unk432[0] = 1;
                p->unk432[1] = 1;
            }
        } else {
            p->unk432[0] = 0;
            p->unk432[1] = 1;
        }
        Player_SetPendingCallback(p, Player_OnMotion10Exit);
        p->actionCountdown = 0;
        p->formCueParameterA = 0;
        p->terrainRecoveryCounter = 0;
        p->formCueParameterB = 0;
    }
    p->tranceTime = 4000;
    if (gEngineFlags & 0x1000)
        Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
    Player_AddStatusFlags(p, 0x100000);
    switch (p->statePhase) {
        case 0: {
            struct ContactPosition v;
            if ((u8)(p->facing - 2) <= 4) {
                p->facing = 4;
                p->heading = 4;
                p->side = 0;
            } else {
                p->facing = 0;
                p->heading = 0;
                p->side = 0;
            }
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0), 64, 1);
            p->heading >>= 2;
            v.x = 0;
            v.y = 0;
            v.z = 15;
            if (p->actionEighteenEnabled || p->kind == PLAYER_KIND_SCRIPTED)
                ActorAttachment_Create(p, 1, &v, 50, 69, 1);
            else
                ActorAttachment_Create(p, 1, &v, 50, 69, 0);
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
                    p->actionMode == PLAYER_MODE_DARK_TRANCE || TestModeFlags(2)) {
                    Player_SetActionPhase(p, 2);
                    p->tranceTime = 4000;
                    if (p->actionMode != PLAYER_MODE_DARK_TRANCE) {
                        Sound_PlaySong(0x4F7);
                        Player_EmitQueuedEffects(p);
                        Player_NotifyActionCategories(p);
                    }
                } else
                    Player_SetActionPhase(p, 3);
            }
            break;
        case 2:
            if ((p->stateFrame & 7) < 7 - (p->stateFrame >> 2))
                Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 10), 64, 1);
            else if (p->actionMode != PLAYER_MODE_DARK_TRANCE) {
                Anim_SetKeyframes(&p->animation, p->animationData, 0xE4, 0, 0);
                Anim_Step(&p->animation, p->animationData);
            } else
                Player_SetAnimation(p, ActorVariant_GetTableValue(0, 10), 64, 1);
            if ((p->actionEighteenDuration += 3) > 32)
                p->actionEighteenDuration = 32;
            p->effectOffsetZ = 30;
            if (++p->stateFrame > 19) {
                if (p->actionMode != PLAYER_MODE_DARK_TRANCE) {
                    p->actionMode = 1;
                    p->tranceCharge = 0;
                } else
                    p->actionMode = 0;
                Player_InitVisualResources(p);
                p->savedSpriteResource = 0xFFFF;
                if (p->unk536 != 0x15 && p->unk536 != 0x31)
                    p->active = 0;
                Player_SetActionPhase(p, 4);
            }
            break;
        case 3:
            if (!p->stateFrame)
                Sound_PlaySong(0x192);
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 10), 64, 1);
            p->effectOffsetZ = 30;
            if (++p->stateFrame > 15)
                Player_SetActionPhase(p, 4);
            break;
        case 4:
            p->effectOffsetZ = 15;
            if (p->actionMode != PLAYER_MODE_DARK_TRANCE) {
                if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 11), 64, 1)) {
                    Player_UpdateFacingSide(p);
                    Player_EnterState(p, 0, 0);
                    if (p->kind == PLAYER_KIND_SCRIPTED) {
                        p->modeChangePending = 1;
                        p->pendingActionMode = 1;
                        Player_UpdateFacingSide(p);
                        PlayerCue_EnterStandUpdate(p);
                        p->pendingAnimationTrigger = 1;
                    }
                }
            } else {
                if (!p->stateFrame)
                    Anim_SetKeyframes(&p->animation, p->animationData, 0xE4, 1, 0);
                Anim_Step(&p->animation, p->animationData);
                if (++p->stateFrame > 29) {
                    Player_UpdateFacingSide(p);
                    Player_EnterState(p, 0, 0);
                    if (p->kind == PLAYER_KIND_SCRIPTED) {
                        p->modeChangePending = 1;
                        p->pendingActionMode = 1;
                        Player_UpdateFacingSide(p);
                        PlayerCue_EnterStandUpdate(p);
                        p->pendingAnimationTrigger = 1;
                    }
                }
            }
            break;
    }
}

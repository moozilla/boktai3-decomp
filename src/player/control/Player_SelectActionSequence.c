#include "global.h"
#include "player/attack/player_grab.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "player/cutscene/player_cue_commands.h"
// confidence=low: action-mode gates and input select the player's next sequence.
void ActorSequence_Begin(struct Player *, s32, s32);
void Player_BeginDirectionSequence(struct Player *, u32);
void Player_StopMovementEffects(struct Player *);
void Player_DrainTranceTime(struct Player *, s32);
s32 Player_TestTetherActionInput(struct Player *);
void Sound_PlaySong(u32);
s32 Trigger_TryOpenNearby(void *);
s32 PileTrap_IsActive(void *);
void PileTrap_Hide(void *);
s32 Player_SelectRequestedActionMode(struct Player *);
s32 Player_GetEventFlags(struct Player *, u32);
void Player_CallCompletionScript(struct Player *);
s32 Player_TestNearbyInteraction(struct Player *);
static inline u32 HasActionFlag(struct Player *p, u32 mask)
{
    if (!p)
        return 0;
    {
        u32 *flags = &p->actionFlags;
        u32 bits = mask;
        return *flags & bits;
    }
}
static inline const struct RuntimePadState *ReloadInput(struct Player *p)
{
    return p->inputKeys;
}
static inline u32 IsSceneFive(struct Player *p)
{
    u32 active = p->active;
    u32 result = 0;
    if (active && p->sceneMode == 5)
        result = 1;
    return result;
}
s32 Player_SelectActionSequence(struct Player *p)
{
    u32 mode;
    if ((gEngineFlags & 0x1000) && (p->state == 10 || p->state == 11))
        return p->state;
    if (p->state != 0x17 && p->controlSlot >= 0 && p->state != 0x26) {
        p->interactionResetCounter = 0;
        p->directionFrame = 0;
        p->terrainRecoveryCounter = 0;
        ActorSequence_Begin(p, 0x17, 0);
    }
    if (p->state != 4 && p->gateCount)
        Player_BeginDirectionSequence(p, p->coordinateAxis);
    mode = p->state;
    if (!p->tranceUnlimited &&
        (p->actionMode == PLAYER_MODE_DARK_TRANCE || p->actionMode == PLAYER_MODE_SOL_TRANCE)) {
        if (!p->tranceTime) {
            if (p->contactSpecial && mode != 0x1E)
                ActorSequence_Begin(p, 0x1E, 0);
            Player_StopMovementEffects(p);
            switch (p->state) {
                default:
                    if (p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                        if (p->state != 11)
                            ActorSequence_Begin(p, 11, 0);
                    } else if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
                        if (p->state != 10)
                            ActorSequence_Begin(p, 10, 0);
                    }
                case 4:
                case 12:
                case 21:
                case 24:
                case 25:
                case 26:
                case 28:
                case 38:
                    break;
            }
            p->tranceTime = 0;
            p->unk432[0] = 0;
            p->unk432[1] = 1;
            return p->state;
        }
        if ((HasActionFlag(p, 0x8000) && p->actionMode == PLAYER_MODE_DARK_TRANCE) ||
            (HasActionFlag(p, 0x10000) && p->actionMode == PLAYER_MODE_SOL_TRANCE))
            Player_DrainTranceTime(p, 3);
        else
            Player_DrainTranceTime(p, 4);
    } else {
        if (p->tranceUnlimited == 1)
            p->tranceTime = 4000;
        else
            p->tranceTime = 0;
    }
    if (p->state == 0x26)
        return 0;
    if (p->directionFrame) {
        if (p->unk432[1]) {
            p->modeChangePending = 1;
            p->pendingActionMode = p->unk432[0];
            p->unk432[1] = 0;
        }
        if (p->contactSpecial) {
            if (p->state != 0x1E)
                ActorSequence_Begin(p, 0x1E, 0);
        } else
            ActorSequence_Begin(p, 0x1D, 0);
        PlayerGrab_ReleasePending();
        Player_StopMovementEffects(p);
        return 0;
    }
    if (mode - 0x1D > 1 && mode != 0x1B && mode != 0x1C && mode != 0x18 && mode != 0x17 &&
        mode != 0x16 && mode != 0x15 && mode != 0x1A && p->positionResetTimer) {
        ActorSequence_Begin(p, 0x15, 0);
        return 0;
    }
    switch (mode) {
        case 6:
            if (Player_TestTetherActionInput(p))
                break;
            Sound_PlaySong(218);
            ActorSequence_Begin(p, 0, 0);
            break;
        default:
            if (p && IsSceneFive(p)) {
                if (((p->inputKeys->pressed & 1) && (u8)Trigger_TryOpenNearby(&p->body)) ||
                    (s16)p->directionHistory[0] == -1 || (ReloadInput(p)->held & 0x100))
                    ActorSequence_Begin(p, 0, 0);
                else
                    ActorSequence_Begin(p, 1, 0);
                break;
            }
            if (p->inputKeys->pressed & 0x200) {
                if (p->actionMode == 6) {
                    ActorSequence_Begin(p, 2, 0);
                    break;
                }
                if (p->tranceUnlimited && (p->actionMode == PLAYER_MODE_DARK_TRANCE ||
                                           p->actionMode == PLAYER_MODE_SOL_TRANCE)) {
                    Sound_PlaySong(402);
                    break;
                }
                if (PileTrap_IsActive(p->actionRequestEffect) &&
                    p->actionMode == PLAYER_MODE_NORMAL) {
                    PileTrap_Hide(p->actionRequestEffect);
                    break;
                }
                mode = Player_SelectRequestedActionMode(p);
                ActorSequence_Begin(p, mode, 0);
                break;
            }
            if (p->inputKeys->pressed & 2) {
                if (p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                    ActorSequence_Begin(p, 38, 0);
                    break;
                }
                if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
                    ActorSequence_Begin(p, 12, 0);
                    break;
                }
                if (Player_GetEventFlags(p, 0x4000))
                    goto cancel;
                if (Player_GetEventFlags(p, 1)) {
                    if (p->statModifierContext.statBOverrideEnabled != 3) {
                    cancel:
                        ActorSequence_Begin(p, 0, 0);
                        Player_CallCompletionScript(p);
                        break;
                    }
                    ActorSequence_Begin(p, 3, 0);
                    break;
                }
                ActorSequence_Begin(p, 3, 0);
                break;
            }
            if (p->inputKeys->pressed & 1) {
                if (p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                    if (p->historyDirectionMode == 1)
                        ActorSequence_Begin(p, 38, 0);
                    else
                        ActorSequence_Begin(p, 38, 3);
                    break;
                }
                if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
                    if (p->historyDirectionMode == 1)
                        ActorSequence_Begin(p, 12, 0);
                    else
                        ActorSequence_Begin(p, 12, 3);
                    break;
                }
                if (p->actionMode == PLAYER_MODE_NORMAL && Player_TestNearbyInteraction(p)) {
                    Sound_PlaySong(218);
                    ActorSequence_Begin(p, 6, 0);
                    break;
                }
                if ((u8)Trigger_TryOpenNearby(&p->body)) {
                    ActorSequence_Begin(p, 0, 0);
                    break;
                }
                if (!p->actionMode && PileTrap_IsActive(p->actionRequestEffect)) {
                    ActorSequence_Begin(p, 20, 0);
                    break;
                }
                ActorSequence_Begin(p, 7, 0);
                break;
            }
            if ((s16)p->directionHistory[0] == -1 || (p->inputKeys->held & 0x100) ||
                p->historyDirectionMode == 1) {
                ActorSequence_Begin(p, 0, 0);
            } else
                ActorSequence_Begin(p, 1, 0);
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 37:
        case 38:
            break;
    }
    return 0;
}

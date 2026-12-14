#include "engine/engine_globals.h"
#include "system/game_state/game_state.h"
#include "player/core/player_core.h"
#include "engine/ram.h"
#include "engine/runtime_input.h"

/* tentative: reads the action mode from the script and installs its callback and input slot */

void Player_UpdateActionModeMovement(struct Player *);
void Player_UpdateInteractionMovement(struct Player *);
static void (*sPlayerActionModeUpdates[])(struct Player *) = {
    Player_UpdateActionModeMovement,
    Player_UpdateActionModeMovement,
    Player_UpdateActionModeMovement,
    NULL,
    NULL,
    NULL,
    Player_UpdateInteractionMovement,
};

void Player_UpdateLinkModeMovement(struct Player *);
void Player_EnterState(struct Player *, u32, u32);
void Player_ClearDirectionHistory(struct Player *);

s32 Player_InitActionMode(struct Player *p)
{
    s32 i;

    p->kind = PLAYER_KIND_CONTROLLED;
    p->tranceUnlimited = 0;
    if (Script_SeekToKeyword('k')) {
        p->actionMode = Script_GetValue();
        if (p->actionMode == PLAYER_MODE_DARK_TRANCE || p->actionMode == PLAYER_MODE_SOL_TRANCE)
            p->tranceUnlimited = 1;
    } else {
        p->actionMode = gGameState->form;
    }
    if (p->actionMode == PLAYER_MODE_SABATA)
        p->timedEventSlot = 1;
    else
        p->timedEventSlot = 0;
    Player_RecalculateDerivedStats(p);
    if (gEngineFlags & 0x1000) {
        for (i = 0; i < 2; i++)
            gPlayerInitialSlotValues[i] = 0;
        p->updateCallback = Player_UpdateLinkModeMovement;
    } else {
        p->updateCallback = sPlayerActionModeUpdates[p->actionMode];
    }
    p->stateEntered = 1;
    Player_EnterState(p, 0, 0);
    p->pendingCallback = NULL;
    p->inputKeys = &gPadState[p->slot];
    Player_ClearDirectionHistory(p);
    if (p->slot == 0) {
        p->sceneMode = gPlayerInteractionMode;
        p->unk536 = gPlayerScriptState;
        p->active = gPlayerPassageState;
        for (i = 0; i < 2; i++)
            p->scriptStatus[i] = gPlayerInitialSlotValues[i];
    } else {
        s32 j;
        p->sceneMode = 0;
        p->unk536 = 0;
        p->active = 0;
        for (j = 0; j < 2; j++)
            p->scriptStatus[j] = 0;
    }
    p->catalogSavedOption = gGameState->values08[4];
    if (p->scriptStatus[1] != 0)
        p->catalogSavedOption = gPlayerSavedMenuOption;
    p->modeChangePending = 0;
    p->contactThresholdReady = 0;
    p->unk432[1] = 0;
    p->historyDirectionMode = 0;
    p->actionRequestRestricted = 0;
    p->recoilEffectCount = 0;
    return 0;
}

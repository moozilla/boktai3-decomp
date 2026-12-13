#include "global.h"
#include "engine/video/render.h"
#include "engine/runtime.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/input.h"
#include "system/game_state/game_state.h"
#include "link/session/session_save.h"
void System_ShutdownAndSoftReset(void);
void SceneLifecycle_InitSceneState(void);
void Script_ResetLocalVariables(void);
u32 Script_Call(u32, u32);
void Script_RunMainBlock(void);
s32 SceneLifecycle_IsTransitionBlocked(void);
void TaskSystem_KillBelowPersistenceLevel(u32);
void SceneLifecycle_OnTransitionCleanup(void);
void SceneLifecycle_ReleaseSceneResources(void);
void GameState_BackupActiveRegions(void);
void GameState_RestoreActiveRegions(void);
void Script_SetEntryProcedure(s32);
void SunClock_Refresh(void);
s32 SceneLifecycle_UpdateTask(struct SceneRuntimeTask *task)
{
    if (!gSceneDialogActive) {
        if ((gPadState[0].held & B_BUTTON) && (gPadState[0].held & A_BUTTON) &&
            ((SELECT_BUTTON | START_BUTTON) & gPadState[0].held) ==
                (SELECT_BUTTON | START_BUTTON)) {
            System_ShutdownAndSoftReset();
            return 0;
        }
    } else
        gSceneDialogActive = 0;
    {
        u32 state = task->state;
        switch (state) {
            case 0: {
                u16 procedure;
                u32 *active;
                u32 next;
                gRegionOverride = state;
                active = &gSceneEntryActive;
                next = 1;
                *active = next;
                gSceneTransitionFlags = state;
                task->counter = state;
                SceneLifecycle_InitSceneState();
                Script_ResetLocalVariables();
                procedure = gScriptEntryProcedure;
                if (!procedure)
                    goto no_procedure;
                Script_Call(procedure, 0);
                if (procedure << 16)
                    goto ran_procedure;
            no_procedure:
                Script_RunMainBlock();
            ran_procedure:;
                *active = state;
                task->state = next;
                gSceneTransitionActive = state;
                break;
            }
            case 1:
                if (task->counter <= 0) {
                    if (gSceneTransitionFlags) {
                        if (gEnginePauseFlags & 2)
                            break;
                        if (!SceneLifecycle_IsTransitionBlocked()) {
                            gSceneControlWord0 = 0;
                            gSceneControlWord3 = 0;
                            gSceneTransitionActive = state;
                            {
                                u32 mask = ~14;
                                gEnginePauseFlags &= mask;
                            }
                            TaskSystem_KillBelowPersistenceLevel(1);
                            task->counter = 3;
                            {
                                u16 *ptr = &gDispCntShadow;
                                u32 mask = ~0xE00;
                                *ptr &= mask;
                            }
                            gFadeMultiplier = 0x40;
                            break;
                        }
                    }
                    if (!(gEnginePauseFlags & 2))
                        gSceneUnpausedFrames++;
                    break;
                }
                task->counter--;
                if (task->counter > 0)
                    break;
                SceneLifecycle_OnTransitionCleanup();
                SceneLifecycle_ReleaseSceneResources();
                if (gEngineFlags & 0x200) {
                    gEngineFlags &= ~0x200;
                    if (gEnginePauseFlags & 8)
                        gEnginePauseFlags &= ~8;
                }
                if (gSceneTransitionFlags & 0x10)
                    GameState_BackupActiveRegions();
                else if (gSceneTransitionFlags & 0x100) {
                    GameState_RestoreActiveRegions();
                    Script_SetEntryProcedure(*(s16 *)&gGameState->unk5A4);
                }
                task->state = 0;
                break;
        }
    }
    if (gSleepResumePending) {
        SunClock_Refresh();
        gSleepResumePending = 0;
    }
    if (gSessionState->playFrames <= 0xFFFFFFFE)
        gSessionState->playFrames++;
    gRuntimeFrameCounter++;
    if (gPlayTimeCounterEnabled) {
        if (gGameState->unk614 <= 0x7FFFFFFE)
            gGameState->unk614++;
    }
    return 0;
}

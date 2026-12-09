#ifndef GUARD_INCLUDE_MINIGAMES_RESULT_GAME_RESULT_MENU_H
#define GUARD_INCLUDE_MINIGAMES_RESULT_GAME_RESULT_MENU_H

#include "minigames/result_game/result_tutorial.h"

/* The result menu file (0801B49C-0801D104): the transformation result screen and its timing
 * game. Its .rodata holds the game's per-level tables (0824DB2D, 0824DB8A), which the tutorial
 * reads too. */

extern const u8 gResultGameTargetWidthByDifficulty[];
extern const s32 gResultGamePlayerVelocityByLevel[];
extern const u8 gResultGameAccelerationDelayByLevel[];
extern const u8 gResultGameDecelerationByLevel[];
extern const u8 gResultGameTargetSpeedByDifficulty[];
extern const s32 gResultGamePressStepByLevel[];

int ResultMenu_ConfigureLayers(int value, int mode);
void ResultMenu_SetPhase(struct ResultMenu *menu, void (*update)(struct ResultMenu *));
u32 ResultMenu_IsPhaseStart(struct ResultMenu *menu);
int ResultMenu_InitializeLayer(void);
void Transformation_ComputeResultEquipment(u32 equipmentSlot, u32 consumableSlot,
                                           struct SceneValueEquipment *result);
void Transformation_ApplyResult(struct ResultMenu *menu);
void Transformation_ReportResult(struct ResultMenu *menu);
void Transformation_Charge(struct ResultMenu *menu);
void Transformation_Reveal(struct ResultMenu *menu);
void Transformation_Finish(struct ResultMenu *menu);
int ResultMenu_CreateGraphics(struct ResultMenu *menu);
s32 ResultGame_InitializeDisplay(struct ResultMenu *menu);
void ResultMenu_EnqueueMarker(struct ResultMenu *menu);
void ResultMenu_UpdateMarkers(struct ResultMenu *menu);
void ResultGame_ShowPressMarker(struct ResultMenu *menu);
void ResultGame_HidePressMarker(struct ResultMenu *menu);
void ResultGame_ShowTargetMarker(struct ResultMenu *menu);
void ResultGame_HideTargetMarker(struct ResultMenu *menu);
void ResultGame_SetTrackingVisibility(struct ResultMenu *menu);
void ResultGame_SetPressVisibility(struct ResultMenu *menu);
int ResultMenu_SendCommand(struct ResultMenu *menu, int command, int count, u16 *args);
s32 ResultMenu_UpdateDisplay(struct ResultMenu *menu);
int ResultMenu_DestroyGraphics(struct ResultMenu *menu);
void ResultMenu_UpdateIntro(struct ResultMenu *menu);
void ResultMenu_Countdown(struct ResultMenu *menu);
void ResultGame_SetUpdateCallback(struct ResultMenu *menu, void (*callback)(struct ResultMenu *));
void ResultGame_UpdatePlayerMarker(struct ResultMenu *menu);
void ResultGame_ScoreAlignment(struct ResultMenu *menu);
void ResultGame_TrackTarget(struct ResultMenu *menu);
void ResultGame_ScorePress(struct ResultMenu *menu);
void ResultGame_HandlePress(struct ResultMenu *menu);
void ResultGame_TimedPress(struct ResultMenu *menu);
void ResultGame_Update(struct ResultMenu *menu);
void ResultGame_Finish(struct ResultMenu *menu);
int ResultMenu_Update(struct ResultMenu *menu);
s32 ResultMenu_OnTaskExit(void *task);
int ResultMenu_ReadScript(struct ResultMenu *menu);
int ResultMenu_Initialize(struct ResultMenu *menu, void *owner, void *unused);
void *ResultMenu_Open(void *a, void *b);

#endif

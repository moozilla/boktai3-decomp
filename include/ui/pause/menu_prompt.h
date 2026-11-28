#ifndef GUARD_MENU_PROMPT_H
#define GUARD_MENU_PROMPT_H

#include "ui/pause/scene_hud_display.h"

void MenuPrompt_BeginPulseDisplay(struct SceneHudState *hud);
void MenuPrompt_RampDisplay(struct SceneHudState *hud);
void MenuPrompt_UpdateChoice(struct SceneHudState *hud);
void MenuPrompt_FadeChoice(struct SceneHudState *hud);
void MenuPrompt_UpdateDetail(struct SceneHudState *hud);
void MenuPrompt_FinishDelayedChoice(struct SceneHudState *hud);
void MenuPrompt_UpdatePageExit(struct SceneHudState *hud);
void MenuPrompt_WaitForChildPhase(struct SceneHudState *hud);
void Hud_UpdateFirstPostScriptWait(struct SceneHudState *hud);
void MenuPrompt_PulseDisplay(struct SceneHudState *hud);
s32 Hud_GetScaledRetryCount(void);
void MenuPrompt_ResumeChild(struct SceneHudState *hud);
void MenuPrompt_UpdateSelectionSprites(struct SceneHudState *hud);
void Hud_InitRetryPanel(struct SceneHudState *hud);
void MenuPrompt_BeginAccountMenu(struct SceneHudState *hud);

#endif

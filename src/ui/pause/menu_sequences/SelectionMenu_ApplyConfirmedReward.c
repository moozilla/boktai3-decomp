#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

s32 Anim_Step(void *, void *);
void Sound_PlaySong(u32);
s32 MessageWindow_ShowMessage(s32);
s32 PauseMenu_UpdateBinaryChoice(struct SceneHudState *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void SelectionMenu_UpdateConfirmInput(struct SceneHudState *);
void MenuSequence_BeginAccountExit(struct SceneHudState *);

void SelectionMenu_ApplyConfirmedReward(struct SceneHudState *p)
{
    s32 result;

    Anim_Step(&p->accountAnimation, &p->accountResource);
    result = PauseMenu_UpdateBinaryChoice(p);
    if (result == 0) {
        Sound_PlaySong(0xDE);
        MessageWindow_ShowMessage(7);
        Hud_SetUpdateCallback(p, SelectionMenu_UpdateConfirmInput);
    } else if (result == 1) {
        Sound_PlaySong(0xDD);
        {
            s32 *balance = &gGameState->menuRewardBalance;
            *balance += (p->selectedQuantity - 1) * 50;
            if (*balance > 9999)
                gGameState->menuRewardBalance = 9999;
        }
        p->primaryEffectRequested = result;
        p->primaryEffectMode = 2;
        MenuSequence_BeginAccountExit(p);
    }
}

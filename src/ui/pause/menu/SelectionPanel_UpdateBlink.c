#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
#include "ui/pause/scene_hud_display.h"

void PlayerPanel_ClearNoticeTiles(struct SceneHudState *);
void PauseMenu_InitHeaderTilemap(struct SceneHudState *);

void SelectionPanel_UpdateBlink(struct SceneHudState *p)
{
    if (p->actionOwner->actionMode != PLAYER_MODE_SABATA) {
        if (gGameState->unspentStatPoints > 0) {
            if (p->pageTransitions[1] <= 29)
                PlayerPanel_ClearNoticeTiles(p);
            else
                PauseMenu_InitHeaderTilemap(p);
            if (++p->pageTransitions[1] > 59)
                p->pageTransitions[1] = 0;
        } else {
            PlayerPanel_ClearNoticeTiles(p);
        }
    }
}

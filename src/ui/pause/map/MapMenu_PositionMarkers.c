#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

void MapMenu_PositionMarkers(struct SceneHudState *p)
{
    struct GameState *state = gGameState;

    p->currentMapPage = p->floorLocations[(s16)state->savedY].page;
    p->mapPositionX = p->floorLocations[(s16)state->savedY].x * 4;
    p->mapPositionY = p->floorLocations[(s16)state->savedY].y * 4;
    if ((s16)state->savedX == (s16)state->savedZ && state->unk5AA >= 0) {
        p->otherMapPage = p->floorLocations[(s16)state->unk5B2].page;
        p->otherMapX = p->floorLocations[(s16)state->unk5B2].x * 4;
        p->otherMapY = p->floorLocations[(s16)state->unk5B2].y * 4;
        if ((s16)state->savedY == (s16)state->unk5B2) {
            p->mapPositionX -= 4;
            p->otherMapX += 4;
        }
    } else
        p->otherMapPage = 255;
}

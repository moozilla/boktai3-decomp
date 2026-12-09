#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

extern const struct SceneHudNavigationPage *const gMapAreaNavigationPages[];
extern const struct MapFloorLocation *const gMapAreaFloorLocations[];

s32 MenuSequence_GetSelectedMessage(void)
{
    struct GameState *state = gGameState;
    s32 result;

    if ((s16)state->savedX <= 5) {
        const struct SceneHudNavigationPage *pages = gMapAreaNavigationPages[(s16)state->savedX];
        const struct MapFloorLocation *floors = gMapAreaFloorLocations[(s16)state->savedX];

        result = pages[floors[(s16)state->savedY].page].message;
    } else {
        result = (s16)state->savedX + 56;
    }
    return result;
}

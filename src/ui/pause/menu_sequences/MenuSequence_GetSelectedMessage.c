#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

/* Per-area, per-floor record naming the navigation page that floor shows. */
struct MapFloorPage {
    u8 page;
    u8 unknown1[3];
};

extern const struct SceneHudNavigationPage *const gUnk_08611BA8[];
extern const struct MapFloorPage *const gUnk_08611BC0[];

s32 MenuSequence_GetSelectedMessage(void)
{
    struct GameState *state = gGameState;
    s32 result;

    if ((s16)state->savedX <= 5) {
        const struct SceneHudNavigationPage *pages = gUnk_08611BA8[(s16)state->savedX];
        const struct MapFloorPage *floors = gUnk_08611BC0[(s16)state->savedX];

        result = pages[floors[(s16)state->savedY].page].message;
    } else {
        result = (s16)state->savedX + 56;
    }
    return result;
}

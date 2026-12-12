#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"

u32 GameState_GetMapRevealFlag(u32);
void MapScreen_RefreshAreaDisplay(struct SceneHudState *);

u32 MapMenu_SelectDirection(struct SceneHudState *p)
{
    const struct SceneHudNavigationPage *pages = p->navigationPages;
    s32 page = -1;
    u32 result;

    if (gPadState[0].pressed & DPAD_UP) {
        if (p->navigationDestinations[0] != -1) {
            page = p->navigationDestinations[0];
            if (GameState_GetMapRevealFlag(pages[page].map))
                p->showAllMapLinks = 1;
            else
                p->showAllMapLinks = 0;
        }
    } else if (gPadState[0].pressed & DPAD_DOWN) {
        if (p->navigationDestinations[1] != -1) {
            page = p->navigationDestinations[1];
            if (GameState_GetMapRevealFlag(pages[page].map))
                p->showAllMapLinks = 1;
            else
                p->showAllMapLinks = 0;
        }
    } else if (gPadState[0].pressed & DPAD_LEFT) {
        if (p->navigationDestinations[2] != -1) {
            page = p->navigationDestinations[2];
            if (GameState_GetMapRevealFlag(pages[page].map))
                p->showAllMapLinks = 1;
            else
                p->showAllMapLinks = 0;
        }
    } else if (gPadState[0].pressed & DPAD_RIGHT) {
        if (p->navigationDestinations[3] != -1) {
            page = p->navigationDestinations[3];
            if (GameState_GetMapRevealFlag(pages[page].map))
                p->showAllMapLinks = 1;
            else
                p->showAllMapLinks = 0;
        }
    }
    if (page < 0)
        result = 0;
    else {
        p->navigationPage = page;
        MapScreen_RefreshAreaDisplay(p);
        result = 1;
    }
    return result;
}

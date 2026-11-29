#include "global.h"
#include "engine/engine.h"
#include "ui/widgets/scene_input.h"
#include "ui/pause/scene_hud_display.h"

/* HUD interpretation and descriptive names are tentative. */
void Hud_InitializePanelTransition(struct SceneHudState *hud)
{
    struct SceneInputPackedPosition offset;
    if (gEngineFlags & 0x1000) {
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
        AnimSprite_InitLinked(&hud->controlAnimation, &hud->controlAnimationResource, 0x1c, 0x10031,
                              0, 0, 60, &offset);
    } else {
        offset.x = 8;
        offset.y = 32;
        offset.z = 0;
        AnimSprite_InitLinked(&hud->controlAnimation, &hud->motionResource, 0x68, 0x10031, 0, 0, 60,
                              &offset);
        hud->actionRefreshRequested = 0;
    }
}

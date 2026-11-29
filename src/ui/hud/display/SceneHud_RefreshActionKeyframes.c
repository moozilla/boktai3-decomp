#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void SceneHud_RefreshActionKeyframes(struct SceneHudState *hud)
{
    if (hud->actionOwner->actionRequest.latched && (++hud->actionTransferDelay & 1))
        Anim_LoadKeyframe(&hud->primaryWidgets[0], &hud->motionResource, 0xC9, 1);
    else
        Anim_LoadKeyframe(&hud->primaryWidgets[0], &hud->motionResource,
                          (u16)(hud->actionOwner->actionRequest.kind + 0x184), 1);
    Anim_LoadKeyframe(&hud->secondaryWidgets[0], &hud->motionResource,
                      hud->actionOwner->statModifierContext.actionKind, 1);
}

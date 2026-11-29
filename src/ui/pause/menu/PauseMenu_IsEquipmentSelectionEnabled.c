#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "ui/pause/scene_hud_display.h"

s32 PauseMenu_IsEquipmentSelectionEnabled(struct SceneHudState *p)
{
    if (gEngineFlags & 0x1000)
        return 0;
    if ((u8)(p->actionOwner->actionMode - 1) <= 1)
        return 1;
    return 0;
}

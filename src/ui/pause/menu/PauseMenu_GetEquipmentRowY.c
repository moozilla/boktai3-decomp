#include "global.h"

struct SceneHudState;

s32 PauseMenu_GetEquipmentRowY(struct SceneHudState *hud, s32 row, s32 selection, s32 count,
                               s32 slide)
{
    s32 y = 0x88 - slide * 3;
    return y - row * 24;
}

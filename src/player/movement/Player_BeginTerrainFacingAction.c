#include "global.h"
#include "player/core/player_core.h"

s32 Player_BeginTerrainFacingAction(struct Player *p)
{
    u32 direction;
    u16 angle;
    u32 mask;

    if (p->actionMode == 5) {
        p->modeChangePending = 1;
        p->pendingActionMode = 1;
    }
    p->actionActive489 = 1;
    p->directionFrame = 50;
    Player_SetPositionResetDuration(p, 60);
    p->contactSpecial = 0;
    p->terrainRecoveryCounter = 0;
    angle = Math_Atan2(p->body.position.x - p->terrainTarget->x,
                       p->body.position.z - p->terrainTarget->z);
    direction = (angle + 96) >> 6;
    mask = 3;
    mask &= direction;
    p->facing = mask * 2 + 1;
    if (p->facing > 4) {
        p->heading = (8 - p->facing) >> 1;
        p->side = 1;
    } else {
        p->heading = p->facing >> 1;
        p->side = 0;
    }
    p->contactActionTag = 0xE6;
    p->actionPhase488 = 0;
    return 10;
}

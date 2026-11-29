#include "engine/video/render.h"
#include "effects/screen/background_flash.h"
#include "engine/math/monster_particle_random.h"
void BackgroundFlash_UpdateScrolling(struct BackgroundFlashController *controller)
{
    s32 cameraX = (s16)gCameraOrigin[0] + gCamera.offsetX;
    s32 cameraY = (s16)gCameraOrigin[1] + gCamera.offsetY;
    s32 x, y, tileX, tileY;
    if (!controller->retargetTimer) {
        controller->retargetTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 127) + 128;
        controller->targetSpeed = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) - 1;
    } else {
        --controller->retargetTimer;
    }
    if (!(controller->frame & 15)) {
        if (controller->speed < controller->targetSpeed)
            ++controller->speed;
        else if (controller->speed > controller->targetSpeed)
            --controller->speed;
    }
    if (controller->frame & 1) {
        controller->xOffsets[0] += 3 + controller->speed;
        controller->yOffsets[0] -= 8 + controller->speed;
    } else {
        controller->xOffsets[1] += 6 + controller->speed;
        controller->yOffsets[1] -= 16 + controller->speed;
    }
    x = (cameraX + controller->xOffsets[controller->page]) & 255;
    y = (cameraY + controller->yOffsets[controller->page]) & 255;
    tileX = Div(cameraX - 128, 8);
    tileY = Div(cameraY - 128, 8) & ~1;
    BgGfx_LoadTilemapSimple(1, tileX, tileY, x, y);
}

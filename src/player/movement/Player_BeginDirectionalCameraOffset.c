#include "bosses/vanargand/vanargand_projectiles.h"
#include "global.h"
#include "player/player.h"
extern const s16 gSineTable[];
void Player_BeginDirectionalCameraOffset(struct Player *p)
{
    if (p->cameraOffsetActive == 0) {
        s32 angle = ((p->coordinateAxis + 1) & 7) << 5;
        p->cameraOffsetX = -VanargandProjectile_Scale(gSineTable[(angle + 64) & 255] * 800);
        p->cameraOffsetY = 0;
        p->cameraOffsetZ = -VanargandProjectile_Scale(gSineTable[angle] * 800);
        p->cameraOffsetActive = 1;
    }
}

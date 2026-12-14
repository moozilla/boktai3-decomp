#include "player/player.h"
extern s16 gSineTable[];

static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}

// confidence=low: initializes a fixed radial offset opposite the stored action heading.
void Player_InitFacingDriftOffset(struct Player *p)
{
    if (!p->cameraOffsetActive) {
        u32 angle;
        p->cameraTarget.x = p->body.position.x;
        p->cameraTarget.y = p->body.position.y + 150;
        p->cameraTarget.z = p->body.position.z;
        angle = ((p->coordinateAxis + 1) & 7) << 5;
        p->cameraOffsetX = -scale(gSineTable[(angle + 64) & 255] * 800);
        p->cameraOffsetY = 0;
        p->cameraOffsetZ = -scale(gSineTable[angle] * 800);
        p->cameraOffsetActive = 1;
    }
}

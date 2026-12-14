#include "global.h"
#include "player/player_status_flags.h"

extern s16 gSineTable[];
void Player_PlayLocalSong(s32, u32);
void Collider_SetPosition(void *, void *, u32);
s32 Collider_Refresh(void *);
void Player_EmitSweepSpark(struct Player *, struct ContactPosition *, s32, u32, s32);

static inline s32 scale(s32 product)
{
    return product >= 0 ? product >> 12 : -((-product) >> 12);
}

s32 Player_UpdateSweepAction(struct Player *p)
{
    s32 angle;
    struct PlayerStatModifierContext *q = &p->statModifierContext;
    if (q->contactTimer == 0) {
        if (p->actionMode == PLAYER_MODE_NORMAL)
            Player_PlayLocalSong(p->slot, 0x38C);
        else
            Player_PlayLocalSong(p->slot, 0x38B);
    }
    if (++q->contactTimer <= q->swingFrames) {
        if (p->side) {
            angle = q->contactHeading - q->contactTimer * q->motionSpeed + 0x120;
            angle &= 255;
        } else {
            angle = q->contactHeading + 0x100 + q->contactTimer * q->motionSpeed - 0x20;
            angle &= 255;
        }
        q->contactDestination.x =
            q->contactOrigin.x + scale(gSineTable[(angle + 64) & 255] * 160);
        q->contactDestination.y = q->contactOrigin.y;
        q->contactDestination.z = q->contactOrigin.z + scale(gSineTable[angle] * 160);
        Collider_SetPosition(&q->attackCollider, &q->contactDestination, 0);
        Collider_Refresh(&q->attackCollider);
        if (q->savedActionIndex >= 0) {
            Player_AddStatusFlags(p, 0x80000);
            if (q->contactTimer & 1)
                Player_EmitSweepSpark(p, &q->contactOrigin, angle, p->side, q->savedActionIndex);
        }
        return 0;
    }
    return 1;
}

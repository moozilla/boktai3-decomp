#include "global.h"
#include "player/player.h"
struct ContactPosition *MovingPlatform_GetPositionByName(s32);
s32 Player_TestMovementPosition(struct PlayerColliderVector *);
#define PLATFORM_CLAMP_RANGE 100
void Player_ClampInteractionVelocity(struct Player *p)
{
    struct PlayerColliderVector v;
    struct ContactPosition *target;
    v.x = p->body.position.x + p->body.motion.x;
    v.z = p->body.position.z + p->body.motion.z;
    if (p->tetherStatusFlags & 4) {
        target = MovingPlatform_GetPositionByName(p->tetherStatusTag);
        if (v.x <= target->x - PLATFORM_CLAMP_RANGE)
            v.x = target->x - PLATFORM_CLAMP_RANGE;
        else if (v.x >= target->x + PLATFORM_CLAMP_RANGE)
            v.x = target->x + PLATFORM_CLAMP_RANGE;
        if (v.z <= target->z - PLATFORM_CLAMP_RANGE)
            v.z = target->z - PLATFORM_CLAMP_RANGE;
        else if (v.z >= target->z + PLATFORM_CLAMP_RANGE)
            v.z = target->z + PLATFORM_CLAMP_RANGE;
        p->body.motion.x = v.x - p->body.position.x;
        p->body.motion.z = v.z - p->body.position.z;
    } else if (Player_TestMovementPosition(&v)) {
        p->body.motion.x = 0;
        p->body.motion.z = 0;
    }
}

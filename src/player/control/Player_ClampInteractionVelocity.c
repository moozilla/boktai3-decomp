#include "global.h"
#include "player/player.h"
struct SceneVec *MovingPlatform_GetPositionByName(s32);
s32 Player_TestMovementPosition(struct PlayerColliderVector *);
#define PLATFORM_CLAMP_RANGE 100
void Player_ClampInteractionVelocity(struct Player *p)
{
    struct PlayerColliderVector v;
    struct SceneVec *target;
    v.x = p->position.x + p->velocityX;
    v.z = p->position.z + p->velocityZ;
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
        p->velocityX = v.x - p->position.x;
        p->velocityZ = v.z - p->position.z;
    } else if (Player_TestMovementPosition(&v)) {
        p->velocityX = 0;
        p->velocityZ = 0;
    }
}

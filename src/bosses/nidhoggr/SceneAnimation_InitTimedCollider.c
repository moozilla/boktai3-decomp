#include "bosses/nidhoggr/nidhoggr_animation.h"

static const struct ContactPosition sSceneAnimationTimedColliderBounds = {512, 256, 512};
static const struct ContactPosition sSceneAnimationTimedColliderOffset = {3072, 384, 2944};

void SceneAnimation_InitTimedCollider(struct Nidhoggr *boss)
{
    boss->flags[1] = 30;
    Collider_Init(&boss->timedCollider, (u16)boss->actorId, 0x2001, 0, 0x10,
                  &sSceneAnimationTimedColliderBounds, &sSceneAnimationTimedColliderOffset);
    Collider_SetAttackProperties(&boss->timedCollider, 0x7FFF, 200, 0, 0x40000, 30);
    Collider_SetCallback(&boss->timedCollider, 0, 0);
    Sound_PlaySongChecked(0x1bc);
}

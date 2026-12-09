#include "bosses/nidhoggr/nidhoggr_animation.h"

static const struct ContactPosition sBossAttackColliderBounds = {8192, 8192, 8192};
static const struct ContactPosition sBossAttackColliderOffset = {0};
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void BossAttack_ActivateCollider(struct Nidhoggr *boss)
{
    boss->flags[0] = 20;
    Collider_Init(&boss->timedCollider, boss->actorId, 0x2001, 0, 0x10, &sBossAttackColliderBounds,
                  &sBossAttackColliderOffset);
    Collider_SetAttackProperties(&boss->timedCollider, boss->attackPower * 5, 200, 0, 0x40000, 30);
    Collider_SetCallback(&boss->timedCollider, 0, 0);
    Sound_PlaySongChecked(0x1BA);
}

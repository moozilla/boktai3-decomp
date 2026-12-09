#include "bosses/nidhoggr/nidhoggr_animation.h"

extern struct ContactPosition gBossAttackColliderBounds;
extern struct ContactPosition gBossAttackColliderOffset;
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void BossAttack_ActivateCollider(struct Nidhoggr *boss)
{
    boss->flags[0] = 20;
    Collider_Init(&boss->timedCollider, boss->actorId, 0x2001, 0, 0x10, &gBossAttackColliderBounds,
                  &gBossAttackColliderOffset);
    Collider_SetAttackProperties(&boss->timedCollider, boss->attackPower * 5, 200, 0, 0x40000, 30);
    Collider_SetCallback(&boss->timedCollider, 0, 0);
    Sound_PlaySongChecked(0x1BA);
}

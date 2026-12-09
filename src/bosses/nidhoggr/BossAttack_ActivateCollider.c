#include "bosses/nidhoggr/nidhoggr_animation.h"

extern u8 BossAttack_ColliderBounds[];
extern u8 BossAttack_ColliderOffset[];
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void BossAttack_ActivateCollider(struct Nidhoggr *boss)
{
    boss->flags[0] = 20;
    Collider_Init(&boss->timedCollider, boss->actorId, 0x2001, 0, 0x10, BossAttack_ColliderBounds,
                  BossAttack_ColliderOffset);
    Collider_SetAttackProperties(&boss->timedCollider, boss->attackPower * 5, 200, 0, 0x40000, 30);
    Collider_SetCallback(&boss->timedCollider, 0, 0);
    Sound_PlaySongChecked(0x1BA);
}

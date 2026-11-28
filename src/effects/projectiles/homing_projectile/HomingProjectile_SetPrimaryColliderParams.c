#include "effects/projectiles/homing_projectile.h"

void HomingProjectile_SetPrimaryColliderParams(struct HomingParams *params, u16 attack, u16 element,
                                               u16 attackFlags)
{
    params->attack = attack;
    params->element = element;
    params->attackFlags = attackFlags;
}

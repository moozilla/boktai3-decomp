#include "effects/projectiles/homing_projectile.h"

void HomingProjectile_SetSecondaryColliderParams(struct HomingParams *params, u16 shotA, u16 shotB,
                                                 u16 shotC)
{
    params->shotA = shotA;
    params->shotB = shotB;
    params->shotC = shotC;
}

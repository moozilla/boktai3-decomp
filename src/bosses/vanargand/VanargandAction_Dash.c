#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Dash(void *object)
{
    struct VanargandPairAttack *p = object;
    s32 dx, dz;
    struct ContactPosition *destination;
    struct ContactPosition *position;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (!((struct VanargandPairAttack *)object)->variant) {
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SIDE_STRIKE);
            return;
        } else {
            Vanargand_RequestMove(p, VANARGAND_MOVE_DASH);
        }
    }
    destination = p->base.playerPositions[0];
    position = &p->base.body.position;
    dx = destination->x - position->x;
    dz = destination->z - position->z;
    if (dx * dx + dz * dz <= 65535) {
        Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DRAIN);
        Vanargand_SetRequestedMove(p, VANARGAND_MOVE_DRAIN);
    } else if (p->base.actionFinished) {
        Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
    }
    p->base.actionTimer++;
}

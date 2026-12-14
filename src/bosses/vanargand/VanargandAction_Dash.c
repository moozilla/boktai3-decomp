#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Dash(void *object)
{
    struct VanargandPairAttack *p = object;
    s32 dx, dz;
    struct SceneVec *destination;
    struct ContactPosition *position;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (!((struct VanargandPairAttack *)object)->variant) {
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SIDE_STRIKE);
            return;
        } else {
            Vanargand_RequestState(p, VANARGAND_STATE_DASH);
        }
    }
    destination = p->playerPositions[0];
    position = &p->body.position;
    dx = destination->x - position->x;
    dz = destination->z - position->z;
    if (dx * dx + dz * dz <= 65535) {
        Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DRAIN);
        Vanargand_SetRequestedState(p, VANARGAND_STATE_DRAIN);
    } else if (p->finished) {
        Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
    }
    p->actionTimer++;
}

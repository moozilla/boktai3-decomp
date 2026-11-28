#include "objects/passage_barriers/cell_gate.h"
s32 PassageBarrier_TestPassage(struct CellGate *gate)
{
    struct Player *player = gPlayers[0];

    if (player->tetherMode == 4) {
        u32 axis = player->coordinateAxis;

        if (axis == 1 && (gate->flags & 0x10))
            return 1;
        if (axis == 7 && (gate->flags & 8))
            return 1;
        return 0;
    } else {
        if (player->actionMode == 3)
            return 1;
        if ((PassageBarrier_IsSpecialMode() || gPlayers[0]->actionMode == 4) &&
            PassageBarrier_TestPlayerEdge(gate, 40))
            return 1;
    }
    return 0;
}

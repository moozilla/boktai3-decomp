#include "objects/passage_barriers/cell_gate.h"
s32 PassageBarrier_TestTraversalMode(struct CellGate *gate)
{
    if (PassageBarrier_IsSpecialMode() || gPlayers[0]->actionMode == 3 ||
        gPlayers[0]->actionMode == 4)
        return 1;
    return 0;
}

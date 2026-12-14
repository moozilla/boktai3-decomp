#include "objects/passage_barriers/cell_gate.h"
s32 PassageBarrier_TestPlayerHeight(struct CellGate *gate)
{
    if (gPlayers[0]->body.position.y == (s32)(gate->height << 8))
        return 1;
    return 0;
}

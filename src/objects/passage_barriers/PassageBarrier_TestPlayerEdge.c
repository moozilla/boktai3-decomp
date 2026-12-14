#include "objects/passage_barriers/cell_gate.h"
s32 PassageBarrier_TestPlayerEdge(struct CellGate *gate, s32 limit)
{
    s16 value;

    if (gate->flags & 8)
        value = gPlayers[0]->body.position.x;
    else
        value = gPlayers[0]->body.position.z;
    if ((value & 0xFF) <= limit)
        return 1;
    return 0;
}

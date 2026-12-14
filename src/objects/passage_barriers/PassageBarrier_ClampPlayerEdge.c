#include "objects/passage_barriers/cell_gate.h"
void PassageBarrier_ClampPlayerEdge(struct CellGate *gate, s32 limit)
{
    if (gate->flags & 8) {
        u16 x = gPlayers[0]->body.position.x;

        if ((x & 0xFF) >= limit) {
            gPlayers[0]->body.position.x = ((s16)x >> 8 << 8) + limit;
            gPlayers[0]->colliderPosition.x = gPlayers[0]->body.position.x;
        }
    } else {
        u16 z = gPlayers[0]->body.position.z;

        if ((z & 0xFF) >= limit) {
            gPlayers[0]->body.position.z = ((s16)z >> 8 << 8) + limit;
            gPlayers[0]->colliderPosition.z = gPlayers[0]->body.position.z;
        }
    }
}

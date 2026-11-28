#include "objects/passage_barriers/cell_gate.h"
void PassageBarrier_UpdateConditionalBarrier(struct CellGate *gate)
{
    if (PassageBarrier_TestPlayerHeight(gate)) {
        if (PassageBarrier_TestPlayerCell(gate)) {
            if (PassageBarrier_TestTraversalMode(gate))
                PassageBarrier_ClampPlayerEdge(gate, 64);
            else if (gate->registered) {
                if (gate->flags & 32) {
                    gate->registration.cell.flags |= 64;
                } else {
                    TerrainModifiers_UnregisterCell(&gate->registration);
                    gate->registered = 0;
                    Player_BeginTerrainInteraction(gPlayers[0]);
                }
                if (gate->scriptId)
                    Script_Call(gate->scriptId, 0);
            }
        } else {
            if (PassageBarrier_TestTraversalMode(gate) && PassageBarrier_TestPlayerEdge(gate, 64)) {
                if (!gate->registered) {
                    TerrainModifiers_RegisterCell(&gate->registration, gate->cell, 0, gate->height,
                                                  255, 0x82A);
                    gate->registered = 1;
                }
            } else if (gate->registered) {
                TerrainModifiers_UnregisterCell(&gate->registration);
                gate->registered = 0;
            }
        }
    } else if (gate->registered) {
        TerrainModifiers_UnregisterCell(&gate->registration);
        gate->registered = 0;
    }
}

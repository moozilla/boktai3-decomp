#include "objects/passage_barriers/cell_gate.h"
void PassageBarrier_UpdateForcedDirection(struct CellGate *gate)
{
    if (PassageBarrier_TestPlayerHeight(gate)) {
        if (PassageBarrier_TestPlayerCell(gate)) {
            if (!gate->playerInside) {
                gPlayers[0]->gateCount++;
                if (gate->flags & 8)
                    gPlayers[0]->coordinateAxis = 7;
                else
                    gPlayers[0]->coordinateAxis = 1;
                gate->playerInside = 1;
            }
            if (gate->registered) {
                TerrainModifiers_UnregisterCell(&gate->registration);
                gate->registered = 0;
            }
            PassageBarrier_ClampPlayerEdge(gate, 40);
            if (gPlayers[0]->tetherMode != 4 && !PassageBarrier_IsSpecialMode()) {
                struct Player *player = gPlayers[0];
                if (player->actionMode == 3)
                    return;
                if (player->actionMode == 4)
                    return;
                if (gate->flags & 8)
                    Player_BeginDirectionSequence(player, 7);
                else
                    Player_BeginDirectionSequence(player, 1);
            }
        } else {
            if (gate->playerInside) {
                gPlayers[0]->gateCount--;
                gate->playerInside = 0;
            }
            if (!PassageBarrier_TestForcedPassage(gate)) {
                if (!gate->registered) {
                    TerrainModifiers_RegisterCell(&gate->registration, gate->cell, 0, gate->height,
                                                  255, 0x80B);
                    gate->registered = 1;
                }
            } else if (gate->registered) {
                TerrainModifiers_UnregisterCell(&gate->registration);
                gate->registered = 0;
            }
        }
    } else {
        if (gate->playerInside) {
            gPlayers[0]->gateCount--;
            gate->playerInside = 0;
        }
        if (gate->registered) {
            TerrainModifiers_UnregisterCell(&gate->registration);
            gate->registered = 0;
        }
    }
}

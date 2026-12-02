#include "player/cues/player_cue_coordinates.h"
#include "objects/passage_barriers/cell_gate.h"
#include "scene/motion/scene_actor_terrain.h"
s32 PassageBarrier_TestPlayerCell(struct CellGate *gate)
{
    if (SceneActorTerrain_GetCellIndex(&PlayerCue_Coordinates(gPlayers[0])->position) ==
        gate->cell)
        return 1;
    return 0;
}

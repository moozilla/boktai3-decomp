#ifndef GUARD_CELL_GATE_H
#define GUARD_CELL_GATE_H
#include "scene/collision/contact_swarm.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "engine/task.h"
#include "player/player.h"
#include "scene/terrain/terrain_collision.h"
/* Tentative cell-local traversal gate; flags select behavior and constrained axis. */
struct CellGate {
    struct Task task;
    u16 id, unknown1A;
    u8 flags, registered;
    u16 cell, height, playerInside;
    struct TerrainCellOverride registration;
    u32 scriptId;
    void (*update)(struct CellGate *);
};
typedef void (*CellGateUpdate)(struct CellGate *);
s32 PassageBarrier_TestPlayerHeight(struct CellGate *);
s32 PassageBarrier_TestPlayerCell(struct CellGate *);
s32 PassageBarrier_TestPlayerEdge(struct CellGate *, s32);
s32 PassageBarrier_TestForcedPassage(struct CellGate *);
s32 PassageBarrier_TestTraversalMode(struct CellGate *);
void PassageBarrier_ClampPlayerEdge(struct CellGate *, s32);
void TerrainModifiers_UnregisterCell(void *);
void TerrainModifiers_RegisterCell(void *, u32, u32, u32, u32, u32);
void Player_BeginTerrainInteraction(struct Player *);
void Player_BeginDirectionSequence(struct Player *, u32);
static inline u8 PassageBarrier_IsSpecialMode(void)
{
    u32 mode = gPlayerPassageState;
    u32 result = 0;
    if (mode && gPlayerInteractionMode == 5)
        result = 1;
    return result;
}
#endif

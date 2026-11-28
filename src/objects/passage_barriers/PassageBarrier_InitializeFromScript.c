#include "objects/passage_barriers/cell_gate.h"
#include "scene/motion/scene_actor_terrain.h"
void PassageBarrier_UpdatePassageBarrier(struct CellGate *);
void PassageBarrier_UpdateForcedDirection(struct CellGate *);
void PassageBarrier_UpdateConditionalBarrier(struct CellGate *);
s32 PassageBarrier_InitializeFromScript(struct CellGate *gate, u32 id)
{
    struct ContactPackedVector position;

    u32 value;
    u32 cell;
    gate->id = id;
    gate->registered = 0;
    if (Script_SeekToKeyword('t')) {
        value = Script_GetValue();
    } else {
        value = 9;
    }
    gate->flags = value;
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    cell = SceneActorTerrain_GetCellIndex((const struct ContactPosition *)&position);
    gate->cell = cell;
    gate->height = position.y >> 8;
    if (Script_SeekToKeyword('R'))
        gate->scriptId = Script_GetValue();
    else
        gate->scriptId = 0;
    if (gate->flags & 1)
        gate->update = PassageBarrier_UpdatePassageBarrier;
    else if (gate->flags & 2)
        gate->update = PassageBarrier_UpdateForcedDirection;
    else
        gate->update = PassageBarrier_UpdateConditionalBarrier;
    return 0;
}

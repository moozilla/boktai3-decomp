#include "scene/actor/scene_actor_script.h"
static inline u32 CellAt(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline s32 GroundHeight(u32 cell, struct ContactPosition *position)
{
    u8 *override = TerrainModifiers_FindCellOverride(cell, 1);
    u8 *data;
    u32 type;
    s32 height;
    if (override)
        data = override + 4;
    else
        data = gTerrainMap->cells + 12 + cell * 4;
    type = data[0] >> 4;
    height = (data[0] & 15) << 8;
    switch (type) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}
void SceneActorScript_SetPositionFromScript(void)
{
    u32 id = Script_GetKeywordValue('n', 0);
    struct SceneActorScriptPositionView *actor;
    struct ContactPosition *position;
    if (!id)
        return;
    actor = (void *)SceneActorRegistry_FindById(id);
    if (!actor)
        return;
    if (!Script_SeekToKeyword('p'))
        return;
    actor->position.x = Script_GetPc() ? Script_GetValue() : 0;
    actor->position.y = Script_GetPc() ? Script_GetValue() : 0;
    actor->position.z = Script_GetPc() ? Script_GetValue() : 0;
    position = &actor->position;
    actor->cellIndex = CellAt(position->x >> 8, position->z >> 8);
    actor->groundHeight = GroundHeight(actor->cellIndex, position);
    actor->heightOffset = actor->position.y - actor->groundHeight;
    actor->position.y = actor->groundHeight;
}

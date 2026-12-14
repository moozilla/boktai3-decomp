#include "scene/areas/area_effect.h"
#include "engine/engine.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
void AreaEffect_InitializeEntry(struct AreaEffectEntry *, s32, struct ContactPosition *, s32,
                                u32);
static inline s32 AreaEffect_GetCellIndex(struct ContactPosition *pos)
{
    s32 x = pos->x >> 8, z = pos->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline s32 AreaEffect_GetGroundHeight(struct ContactPosition *position)
{
    s32 index = AreaEffect_GetCellIndex(position), height;
    u8 *cell = TerrainModifiers_FindCellOverride(index, 1);
    u32 kind;
    if (cell)
        cell += 4;
    else
        cell = gTerrainMap->cells + 12 + index * 4;
    kind = *cell >> 4;
    height = (*cell & 15) << 8;
    switch (kind) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}
void AreaEffect_AddSpriteFromScript(void)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    struct ContactPosition position;
    u32 kind, rotated;
    if (manager == NULL || manager->count > 15)
        return;
    if (Script_SeekToKeyword('n'))
        manager->entries[manager->count].tag = Script_GetValue();
    else
        manager->entries[manager->count].tag = 0;
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    position.y = AreaEffect_GetGroundHeight(&position);
    if (Script_SeekToKeyword('t'))
        kind = Script_GetValue();
    else
        kind = 0;
    if (Script_SeekToKeyword('r'))
        rotated = Script_GetValue();
    else
        rotated = 0;
    AreaEffect_InitializeEntry(&manager->entries[manager->count], kind, &position, rotated,
                               manager->graphicsId);
    manager->entries[manager->count].enabled = 1;
    if (!manager->visible)
        manager->entries[manager->count].sprite.flags |= 1;
    manager->count++;
}

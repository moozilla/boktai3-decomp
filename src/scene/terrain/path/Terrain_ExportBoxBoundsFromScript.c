#include "global.h"
#include "scene/terrain/terrain_box.h"
#include "system/save/script_reference.h"
u8 *Script_GetPc(void);
u32 Script_GetValue(void);
static inline s32 half(s32 value)
{
    if (value >= 0)
        return value >> 1;
    return -((-value) >> 1);
}
static inline s32 half_shift(s32 value)
{
    if (value >= 0)
        value >>= 1;
    else
        value = -((-value) >> 1);
    return value << 4;
}
s32 Terrain_ExportBoxBoundsFromScript(void)
{
    u16 count;
    struct ScriptUtilityReference ref;
    struct TerrainBox *box;
    if (!Script_GetPc())
        return -1;
    box = Terrain_FindBoxesById(Script_GetValue(), &count);
    if (!box)
        return -1;
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->minX);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->minY << 4);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->minZ);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->maxX);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->maxY << 4);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, box->maxZ);
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, half(box->maxX + box->minX));
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, half_shift(box->maxY + box->minY));
    Script_ReadReference(&ref);
    Script_WriteReferenceValue(&ref, 0, half(box->maxZ + box->minZ));
    return 0;
}

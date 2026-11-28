#include "link/wireless/scene_pool.h"

s32 ScenePool_ParseEntryParameters(struct ScenePoolEntry *entry)
{
    struct ScenePoolVec32 position;
    s32 range;
    entry->scriptId = Script_GetKeywordValue('n', 0);
    entry->kind = Script_GetKeywordValue('t', 1);
    entry->side = Script_GetKeywordValue('a', 0);
    entry->mode = Script_GetKeywordValue('l', 0);
    if (Script_SeekToKeyword('s')) {
        entry->duration = Script_GetValue();
        entry->parameter = Script_GetValue();
    } else {
        entry->duration = 500;
        entry->parameter = 20;
    }
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetPc() ? Script_GetValue() : 0;
        position.y = Script_GetPc() ? Script_GetValue() : 0;
        position.z = Script_GetPc() ? Script_GetValue() : 0;
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    {
        struct ScenePoolVec32 *dst = &entry->position;
        dst->x = position.x << 12;
        dst->y = position.y << 12;
        dst->z = position.z << 12;
    }
    range = Script_GetKeywordValue('r', 20000);
    entry->origin = entry->position.x;
    entry->limit = entry->position.x + (range << 12);
    ScenePool_EnterStateAndClearHistory(entry, 0);
}

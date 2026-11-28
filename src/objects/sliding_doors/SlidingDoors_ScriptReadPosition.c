#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void *ResourceRegistry_GetResource(int);
int Script_SeekToKeyword(int);
int Script_GetValue(void);
void Script_ReadReference(void *);
void Script_WriteReferenceValue(void *, int, int);

void SlidingDoors_ScriptReadPosition(void)
{
    struct SceneObjPool *pool = ResourceRegistry_GetResource(0x85e6);
    int id, i, count, index;
    u32 output[2];
    if (!pool)
        return;
    if (!Script_SeekToKeyword('n'))
        return;
    id = Script_GetValue();
    for (i = 0, count = 0, index = 0; i < pool->count; i++) {
        struct SceneObjSlot *slot = &pool->slots[i];
        if (slot->id == id) {
            count++;
            index = i;
        }
    }
    if (!count)
        return;
    if (count > 1)
        return;
    if (!Script_SeekToKeyword('p'))
        return;
    Script_ReadReference(output);
    Script_WriteReferenceValue(output, 0, pool->slots[index].sprite.position.x);
    Script_ReadReference(output);
    Script_WriteReferenceValue(output, 0, pool->slots[index].sprite.position.y);
    Script_ReadReference(output);
    Script_WriteReferenceValue(output, 0, pool->slots[index].sprite.position.z);
}

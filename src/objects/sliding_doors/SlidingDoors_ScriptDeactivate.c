#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void *ResourceRegistry_GetResource(int);
int Script_SeekToKeyword(int);
int Script_GetValue(void);
void SlidingDoors_BeginLowering(struct SceneObjSlot *);

int SlidingDoors_ScriptDeactivate(void)
{
    struct SceneObjPool *pool = ResourceRegistry_GetResource(0x85e6);
    int found, id, i;
    if (!pool)
        return -1;
    found = 0;
    if (!Script_SeekToKeyword('n'))
        return -1;
    id = Script_GetValue();
    for (i = 0; i < pool->count; i++) {
        struct SceneObjSlot *slot = &pool->slots[i];
        if (slot->id == id) {
            if (Script_SeekToKeyword('p'))
                slot->loweredScript = Script_GetValue();
            if (slot->variant == SCENE_OBJ_INACTIVE || slot->variant == SCENE_OBJ_ACTIVATING) {
                slot->variant = SCENE_OBJ_DEACTIVATING;
                slot->callback = SlidingDoors_BeginLowering;
            }
            found = 1;
        }
    }
    return found;
}

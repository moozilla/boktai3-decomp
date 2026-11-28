#include "global.h"
#include "objects/sliding_doors/scene_object_controller.h"

void *ResourceRegistry_GetResource(int);
int Script_SeekToKeyword(int);
int Script_GetValue(void);
void SlidingDoors_BeginRaising(struct SceneObjSlot *);

int SlidingDoors_ScriptActivate(void)
{
    struct SceneObjPool *pool = ResourceRegistry_GetResource(0x85e6);
    int found, id, i;
    if (!pool)
        return -1;
    found = 0;
    if (!Script_SeekToKeyword('n'))
        return 0;
    id = Script_GetValue();
    for (i = 0; i < pool->count; i++) {
        struct SceneObjSlot *slot = &pool->slots[i];
        if (slot->id == id) {
            if (Script_SeekToKeyword('p'))
                slot->raisedScript = Script_GetValue();
            if (slot->variant == SCENE_OBJ_ACTIVE || slot->variant == SCENE_OBJ_DEACTIVATING) {
                slot->variant = SCENE_OBJ_ACTIVATING;
                slot->callback = SlidingDoors_BeginRaising;
            }
            found = 1;
        }
    }
    return found;
}

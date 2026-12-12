#include "global.h"
#include "engine/ram.h"
#include "player/target_registry/target_registry.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void *, void *);
s32 TargetRegistry_Init(struct MotionTargetList *, void *, void *);
void Task_Kill(void *);
void TargetRegistry_Update(void);
void TargetRegistry_Destroy(void);

void *TargetRegistry_Create(void *a, void *b)
{
    struct MotionTargetList *result = gMotionTargetRegistry.active;
    struct MotionTargetList *list;
    if (result == 0) {
        list = Task_Create(2, sizeof(*list));
        if (list != 0) {
            Task_SetCallbacks(list, TargetRegistry_Update, TargetRegistry_Destroy);
            if (TargetRegistry_Init(list, a, b) < 0) {
                Task_Kill(list);
                return 0;
            }
        }
        result = list;
    }
    return result;
}

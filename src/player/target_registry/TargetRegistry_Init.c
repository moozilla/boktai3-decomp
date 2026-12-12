#include "engine/ram.h"
#include "player/target_registry/target_registry.h"

s32 TargetRegistry_Init(struct MotionTargetList *list, void *unusedA, void *unusedB)
{
    list->head.next = NULL;
    list->unknown1C = 0;
    gMotionTargetRegistry.active = list;
    return 0;
}

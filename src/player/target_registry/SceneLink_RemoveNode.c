#include "global.h"
#include "engine/ram.h"
#include "player/target_registry/target_registry.h"

void SceneLink_RemoveNode(void *object)
{
    struct MotionTarget *target = object;
    struct MotionTargetList *list = gMotionTargetRegistry.active;
    struct MotionTarget *node, *next;

    if (!list)
        return;
    /* Removal assumes an active list has a first node. */
    node = list->head.next;
    if (node == target) {
        list->head = node->link;
        return;
    }
    for (; (next = node->link.next) != NULL; node = node->link.next) {
        if (next == target) {
            node->link = next->link;
            return;
        }
    }
}

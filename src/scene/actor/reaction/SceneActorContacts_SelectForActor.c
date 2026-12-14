#include "scene/collision/scene_actor_contacts.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_status.h"
static inline u8 SceneActorContacts_AreDisabled(void)
{
    u32 mask = 0x40;
    if (gGameState->flags868 & mask)
        return 1;
    return 0;
}
struct SceneActorContactNode *SceneActorContacts_SelectForActor(struct ChaseActor *actor,
                                                                u32 kindMask)
{
    struct ChaseActor *owner = actor;
    struct SceneActorContactManager *manager;
    struct SceneActorContactNode *node, *best;
    s32 distance;
    s32 found;
    struct SceneActorChaseTracking *tracking;
    manager = gSceneActorContactManager;
    if (SceneActorContacts_AreDisabled() || !manager)
        return 0;
    best = 0;
    distance = 0x7FFFFFFF;
    found = -1;
    node = manager->head;
    tracking = &owner->base.tracking;
    for (; node; node = node->next) {
        if ((node->flags & 1) && node->object && (node->kind & kindMask) &&
            SceneActorContacts_CanSelectNode(node) &&
            SceneActorContacts_EvaluateCandidate(node, actor, &distance)) {
            best = node;
            found = (s32)best;
        }
    }
    if (found >= 0) {
        switch (best->kind) {
            case 1:
                best->flags |= 2;
                best->owner = actor;
                break;
            case 2:
            case 4:
                SceneActorChase_ClearWordFlags(&owner->base.statusFlags,
                                               ROOM_ACTOR_STATUS_INTERACTING);
                SceneActorScript_DispatchKindPayload(best->object);
                break;
        }
    }
    ActorStatus_ClearTrackingFlags(tracking, 2);
    return best;
}

#include "scene/actor/scene_actor_effects.h"
#include "player/target_registry/target_registration.h"
#include "scene/motion/scene_actor_chase_shared.h"
void SceneMessages_UnregisterReceiver(void *);
void Shadow_Destroy(void *);
void SceneActorEffects_DestroyGroup(void *);
void TerrainOverlay_QueueRemoveActor(void *);
void SceneBody_Unregister(void *);
void SceneActorRegistry_UnlinkActor(struct ChaseActor *);
void SceneActorEffects_ReleaseResources(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u8 *drawable = actor->base.drawable;
    if (actor->base.drawableKind == 0)
        Sprite_Remove(drawable);
    else
        Anim_Remove(drawable + 0x20);
    Heap_Free(drawable);
    if (SceneActorChase_HasPlacementFlags(actor, 0x100))
        SceneMessages_UnregisterReceiver(actor->base.receiver);
    if (actor->base.shadow[0])
        Shadow_Destroy(actor->base.shadow);
    if (group->effectConfig.active)
        SceneActorEffects_DestroyGroup(&group->effectConfig);
    if (!SceneActorChase_StatusFlags(actor, 0x02000000))
        TerrainOverlay_QueueRemoveActor(&actor->base.body);
    if (SceneActorChase_HasPlacementFlags(actor, 0x200))
        SceneLink_RemoveNode(&group->common.motionTarget);
    SceneBody_Unregister(&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor((void *)actor);
}

#include "scene/actor/scene_actor_state.h"
#include "global.h"
#include "monsters/chase_actor.h"
#include "scene/motion/scene_actor_chase_shared.h"
/* CentipedeBody_Destroy: Ivy_Destroy shape; removes the tentacle segment sprites first (ported by relatives.py, fixed by hand; provisional name) */
void Sprite_Remove(void *);
void Anim_Remove(void *);
void Heap_Free(void *);
void SceneMessages_UnregisterReceiver(void *);
void Shadow_Destroy(void *);
void TerrainOverlay_QueueRemoveActor(void *);
void SceneBody_Unregister(void *);
void Collider_Remove(void *);
void SceneActorRegistry_UnlinkActor(void *);

void CentipedeBody_RemoveSegmentSprites(struct ChaseActor *);
void Centipede_ReleaseMarkedSegmentBody(struct ChaseActor *);
u32 CentipedeBody_Destroy(struct ChaseActor *actor)
{
    u8 *p;
    u32 m;
    CentipedeBody_RemoveSegmentSprites(actor);
    Centipede_ReleaseMarkedSegmentBody(actor);
    p = actor->base.drawable;
    if (actor->base.drawableKind == 0)
        Sprite_Remove(p);
    else
        Anim_Remove(p + 0x20);
    Heap_Free(p);
    m = 0x100;
    if (SceneActorChase_TestField(&actor->base.placementFlags, m))
        SceneMessages_UnregisterReceiver(actor->base.receiver);
    if (*actor->base.shadow == 1)
        Shadow_Destroy(actor->base.shadow);
    m = 0x2000000;
    if ((actor->base.statusFlags & m) == 0)
        TerrainOverlay_QueueRemoveActor(&actor->base.body);

    SceneBody_Unregister(&actor->base.body);
    Collider_Remove(&actor->base.colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}

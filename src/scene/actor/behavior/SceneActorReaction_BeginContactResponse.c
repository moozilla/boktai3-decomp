#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_behavior.h"
#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_chase.h"

void *SceneActorContacts_SelectForActor(void *, u32);
static inline u32 SceneActorReaction_ReadFlags(struct ChaseActor *a, u32 mask, u32 **out)
{
    u32 *f = &a->base.behaviorFlags;
    u32 bits = *f & mask;
    *out = f;
    return bits;
}
// confidence=low: begins a contact reaction after filtering actor and contact flags.
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *a)
{
    struct SceneActorChaseGroup *group = &a->group;
    void *contact;
    u32 *flags;
    u32 result;
    s32 reactionMask;
    struct SceneActorRegistryControl *control;
    if (SceneActorBehavior_MotionBits(0x1010, a))
        goto fail;
    if (!SceneActorReaction_ReadFlags(a, 0x1000000, &flags))
        goto fail;
    if (!SceneActorChase_TrackingFlags(&a->base.tracking, 1))
        goto fail;
    {
        u32 mask = 0x80;
        result = *flags & mask;
        if (result)
            goto fail;
    }
    if (a->group.contactNode) {
        u32 attachmentFlags = ((u8 *)a->group.contactNode)[5];
        if (attachmentFlags & 1)
            goto fail;
        {
            u32 mask = 4;
            mask &= attachmentFlags;
            if (mask)
                goto fail;
        }
    }
    if (!a->base.tracking.limit)
        goto fail;
    result = (u32)SceneActorContacts_SelectForActor(a, 1);
    contact = (void *)result;
    if (!contact) {
    fail:
        return 0;
    }
    control = &group->common.control;
    SceneActorChase_AndWordFlags(flags, 0xFFFEBE3F);
    control->targetId = 0;
    control->field14 = 0;
    control->timer = 0;
    group->contactNode = contact;
    SceneActorChase_SetControl(a, SceneActorControl_OnIdle, 0x10);
    SceneActorTerrain_EnterState(a, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    SceneActorChase_AndWordFlags(flags, ~0x10);
    reactionMask = 0x800;
    a->base.reactionFlags |= reactionMask;
    return 1;
}

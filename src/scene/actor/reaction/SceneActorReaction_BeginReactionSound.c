#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_drawable_flags.h"
void SceneActorReaction_BeginReactionSound(struct ChaseActor *actor)
{
    struct SceneActorReactionGroup *group = (void *)&actor->group.common;
    if (SceneActorReaction_TakePrepared(actor)) {
        SceneActorReaction_ResetRouteControl(actor, &group->control);
        switch (actor->base.category) {
            case 4:
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
                Sound_PlaySong(212);
                break;
            case 1:
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
                Sound_PlaySong(253);
                break;
            case 3:
            case MONSTER_CATEGORY_SKELETON:
            case MONSTER_CATEGORY_SKELETON_GUARD:
            case MONSTER_CATEGORY_SKELETON_ARMED:
            case 21:
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
                Sound_PlaySong(318);
                break;
            case 25:
                SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
                Sound_PlaySong(459);
                break;
        }
        actor->base.colliderA.responseValue = 0;
        ActorStatus_ClearDrawableFlags(actor, 1);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        actor->base.attachmentTimer = 0;
    }
}

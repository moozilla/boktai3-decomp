#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "player/player.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_stagger.h"
#include "monsters/bat.h"

void Bat_ResumeFlight(struct ChaseActor *);

static inline void OrTrackingFlags(struct SceneActorChaseTracking *tracking, u32 bits)
{
    u32 mask = bits;
    mask |= tracking->flags;
    tracking->flags = mask;
}

void Bat_UpdateStagger(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        SceneActorStagger_Begin(actor);
        {
            struct ContactCollider *collider = &actor->base.colliderB;
            collider->flags |= CONTACT_COLLIDER_DISABLED;
        }
    }
    WordFlags_Set(0x100000, &actor->base.statusFlags);
    if (SceneActorDisplacement_Step(&actor->base)) {
        SceneActorStagger_Finish(actor);
        bat->bobPhase = 0;
        if (SceneActorChase_TrackingFlags(&actor->base.tracking, 8)) {
            SceneActorChase_SetMotionFlags(actor, 0x100);
            Bat_StartCurve(actor, (const struct ContactPosition *)&gPlayers[0]->position);
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, 0);
            Bat_ResumeFlight(actor);
        } else {
            OrTrackingFlags(&actor->base.tracking, 8);
            SceneActorChase_SetMotionFlags(actor, 0x100);
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 3);
            Bat_ResumeFlight(actor);
        }
    }
}

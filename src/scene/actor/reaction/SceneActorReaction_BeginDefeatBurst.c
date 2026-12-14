#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "global.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "npc/manager/scene_actor_animation.h"
// confidence=low: emits a defeat burst, runs the optional script and restores idle control.
#include "scene/actor/scene_actor_reaction.h"
#include "engine/math/random.h"
#include "effects/particles/spark_particle.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_control_helpers.h"
void SceneActorPlacement_PlayCategoryEventSound(void *);
void ActorParticles_SpawnWideBurst(void *);
void *Bestiary_GetEntryForActor(u32, u32);
void Bestiary_UnlockEntry(void *);

static inline u32 Flag(struct ChaseActor *actor, u32 maskInput, u32 off)
{
    u32 mask = maskInput;
    return off == 0x2D4 ? actor->base.motionFlags & mask : actor->base.statusFlags & mask;
}

static inline void ResetMotionControl(struct ChaseActor *actor)
{
    actor->base.controlFrame = 0;
    {
        u32 *field = &actor->base.pendingControlFlags;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->base.pendingControl = 0;
}

static inline void InstallIdleControl(struct ChaseActor *actor, void *callback, u32 kind,
                                      u32 prepared)
{
    actor->base.controlEntered = prepared;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = callback;
    ResetMotionControl(actor);
}

static inline void SelectState(struct ChaseActor *actor, u8 state, u8 phase, u8 behavior)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
}

static inline void ResetStateEntry(struct ChaseActor *actor, u32 prepared)
{
    actor->base.stateTimer = 0;
    actor->base.stateEntered = prepared;
}

static inline u8 NextSparkCount(void)
{
    return (Random_NextSample() & 3) + 1;
}

static inline void SpawnDefeatSparks(struct ChaseActor *actor, const struct ContactPosition *range,
                                     s16 height, s16 kind, s16 priority)
{
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 32, 4, height, kind,
                        priority);
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 64, 4, height, kind,
                        priority);
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 94, 4, height, kind,
                        priority);
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 128, 4, height, kind,
                        priority);
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 196, 4, height, kind,
                        priority);
    SparkParticle_Spawn(&actor->base.body.position, NextSparkCount(), range, 240, 4, height, kind,
                        priority);
}

void SceneActorReaction_BeginDefeatBurst(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group;
    struct ContactPosition range;
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    u16 script;
    s16 sparkHeight, sparkKind, sparkPriority;
    u32 completedState;
    group = &actor->group.common;
    completedState = 1;
    if (!SceneActorReaction_TakePrepared(actor))
        return;
    SceneActorReaction_ResetRouteControl(actor, &group->control);
    {
        struct ContactCollider *collider = &actor->base.colliderA;
        collider->flags |= CONTACT_COLLIDER_DISABLED;
        collider->responseValue = 0;
        actor->base.attachmentTimer = 0;
    }
    ActorStatus_SetDrawableFlags(actor, 1);
    sparkHeight = 20;
    sparkKind = 2;
    sparkPriority = 1;
    ActorStatus_ClearDrawableFlags(actor, 2);
    {
        u32 priority = 2;
        if (actor->base.drawableKind == 0)
            ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.priority =
                priority;
        else
            ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.attribute1A =
                priority;
    }
    range.x = 80;
    range.y = 60;
    range.z = 60;
    SpawnDefeatSparks(actor, &range, sparkHeight, sparkKind, sparkPriority);
    if (actor->base.category == MONSTER_CATEGORY_GHOUL ||
        actor->base.category == MONSTER_CATEGORY_MUMMY ||
        actor->base.category == MONSTER_CATEGORY_SKELETON ||
        actor->base.category == MONSTER_CATEGORY_SKELETON_ARMED ||
        actor->base.category == MONSTER_CATEGORY_SKELETON_GUARD ||
        actor->base.category == MONSTER_CATEGORY_IVY ||
        actor->base.category == MONSTER_CATEGORY_VORN)
        Sound_PlaySong(229);
    SceneActorPlacement_PlayCategoryEventSound(actor);
    if (actor->base.category == MONSTER_CATEGORY_GOLEM)
        ActorParticles_SpawnWideBurst(actor);
    script = actor->base.defeatScript;
    if (script) {
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.scriptArguments[0];
        values[4] = actor->base.scriptArguments[1];
        values[5] = actor->base.scriptArguments[2];
        values[6] = actor->base.hitOwners;
        values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
    if (!Flag(actor, 0x4000, 0x2D4) && (u32)(actor->base.category - 11) > 2)
        Bestiary_UnlockEntry(
            Bestiary_GetEntryForActor(actor->base.category, actor->base.paletteOffset));
    InstallIdleControl(actor, SceneActorControl_OnIdle, 16, completedState);
    SelectState(actor, completedState, 0, 2);
    ResetStateEntry(actor, completedState);
    SceneActorRecord_RecordDefeat(actor);
    ActorShadow_Disable(actor->base.shadow);
}

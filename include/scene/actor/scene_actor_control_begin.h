#ifndef GUARD_SCENE_ACTOR_CONTROL_BEGIN_H
#define GUARD_SCENE_ACTOR_CONTROL_BEGIN_H

#include "monsters/chase_actor.h"

/*
 * Switching a room actor to another control: the one operation every monster, boss part and
 * link actor uses to change what it runs each frame (about 700 inlined copies in the ROM).
 *
 * SceneActorChase_SetControl is the routine; Chase_SetCtl, SceneActorTerrain_InstallControl,
 * SceneActorControl_Begin and MonsterInit_SetControl are older names for it that callers still
 * use. SceneActorChase_SetTypedControl is the same code taking a typed actor pointer: three
 * units (bat_restore, golem_2, skeleton_main) only match through it, because the pointer
 * conversion inside the void * form changes agbcc's pseudo numbering and so their stack slots.
 *
 * The routine is two steps, installing the new control and dropping any control that was
 * queued for the next frame (RoomActor.pendingControl). Every copy in the ROM keeps that
 * nesting: written as one flat body, ten units (the skeleton, golem, mummy, dog and ghoul
 * families) get different stack slots.
 */

/* Installs a control: the actor runs CALLBACK as control KIND from its next update. */
static inline void SceneActorChase_InstallControl(void *object, void *callback, u32 kind)
{
    struct ChaseActor *actor = object;
    actor->base.controlEntered = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = callback;
}

/*
 * Drops the control queued for the next frame. The ROM loads the mask (~1) before the flags
 * word in all 122 units that inline this; `pendingControlFlags &= ~1` loads the word first and
 * matches none of them, so the mask stays a local set before the load (a parked constant, left
 * visible on purpose; the original probably passed it to a flag-clearing helper).
 */
static inline void SceneActorChase_ResetMotionControl(void *object)
{
    struct ChaseActor *actor = object;
    actor->base.controlFrame = 0;
    {
        u32 *flags = &actor->base.pendingControlFlags;
        u32 mask = ~1;
        *flags &= mask;
    }
    actor->base.pendingControl = 0;
}

static inline void SceneActorChase_SetControl(void *object, void *callback, u32 kind)
{
    struct ChaseActor *actor = object;
    SceneActorChase_InstallControl(actor, callback, kind);
    SceneActorChase_ResetMotionControl(actor);
}

static inline void SceneActorChase_SetTypedControl(struct ChaseActor *actor, void *control,
                                                   u32 kind)
{
    SceneActorChase_InstallControl(actor, control, kind);
    SceneActorChase_ResetMotionControl(actor);
}

/* Older names for SceneActorChase_SetControl (same code; callers not renamed yet). */
static inline void SceneActorControl_Begin(struct ChaseActor *actor, void *control, u32 kind)
{
    SceneActorChase_SetControl(actor, control, kind);
}

#endif

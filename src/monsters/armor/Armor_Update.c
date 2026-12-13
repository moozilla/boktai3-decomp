#include "monsters/armor/scene_combat_actor.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/collision/scene_body_api.h"
#include "scene/actor/actor_attachment_manager.h"

s32 MessageQueue_GetMessagesById(u32, struct SceneActorRegistryMessage **);
s32 ActorController_SetBehavior(struct SceneCombatActor *, s32);
void Armor_ApplySceneCommands(void *);
void Armor_DispatchTypeUpdate(void *);
void Armor_DispatchBehaviorUpdate(void *);
void ActorController_UpdateAnimation(void *);
void SceneBody_ClearMovementProbe(struct SceneActorBody *);
u32 Terrain_AdjustBlockedMovement(void *, const struct ContactPosition *, struct ContactPosition *,
                                  u32);
void Obj_StepPosition(struct SceneActorBody *);
void Armor_StartAccentPaletteFade(void *);
void SceneEffectPool_Update(void *, const struct ContactPosition *);

static inline s32 Armor_GroundHeight(const struct ContactPosition *position)
{
    struct TerrainCell *properties =
        SceneActorTerrain_GetCell(SceneActorTerrain_GetCellIndex(position));
    u32 kind = properties->shapeAndHeight >> 4;
    s32 height = (properties->shapeAndHeight & 15) << 8;
    switch (kind) {
        case 1:
            height -= ((const u8 *)position)[4];
            break;
        case 2:
            height -= ((const u8 *)position)[0];
            break;
    }
    return height;
}

static inline void Armor_Decay(s16 *value)
{
    s16 v = *value;
    if (v == -1)
        *value = 0;
    else
        *value = v >> 1;
}

static inline void Armor_UpdateParticle(struct BouncingSceneParticle *particle)
{
    if (particle->update)
        Callback_InvokeActor(particle, particle->update);
}

static inline void *Armor_MovementProbe(struct SceneActorBody *body)
{
    return body->movementProbe;
}

static inline void Armor_ResolveMotion(void *probe, struct ContactPosition *position,
                                       struct ContactPosition *motion,
                                       struct SceneCombatActor *actor)
{
    union SceneActorRegistryPackedPosition candidate;
    candidate.packed.x = position->x + motion->x;
    candidate.packed.y = position->y + motion->y;
    candidate.packed.z = position->z + motion->z;
    candidate.packed.padding = 16;
    if (Terrain_AdjustBlockedMovement(probe, position, &candidate.position, actor->body.mode)) {
        SceneActorTerrain_Subtract(motion, &candidate.position, position);
    }
}

/* Drain messages, resolve body motion, and advance Armor components. */
s32 Armor_Update(struct SceneCombatActor *actor)
{
    struct SceneActorRegistryMessage *message;
    s32 count;
    s32 i;

    count = MessageQueue_GetMessagesById(actor->actorId, &message);
    while (count > 0) {
        switch (*(u16 *)message->data) {
            case 0:
                if (actor->flags & 0x8000) {
                    actor->flags &= 0x73FF;
                    if (actor->behavior == 0x2C) {
                        ActorController_SetBehavior(actor, 0x2D);
                    } else {
                        ActorController_SetBehavior(actor, 1);
                        actor->behaviorPhase = 0xFF;
                    }
                    actor->colliderGroup.colliders[1].flags &= 0xFFFB;
                    actor->colliderGroup.colliders[2].flags &= 0xFFFB;
                    MotionTarget_ClearFlag(&actor->colliderGroup.motionTarget,
                                           MOTION_TARGET_UNAVAILABLE);
                }
                break;
            case 1:
                if (!(actor->flags & 0x8000)) {
                    actor->flags |= 0x8000;
                    ActorController_SetBehavior(actor, 0);
                    actor->colliderGroup.colliders[1].flags |= 4;
                    actor->colliderGroup.colliders[2].flags |= 4;
                    MotionTarget_SetFlag(&actor->colliderGroup.motionTarget,
                                         MOTION_TARGET_UNAVAILABLE);
                }
                break;
            case 2:
                if (actor->flags & 0x8000) {
                    actor->flags &= 0xF3FF;
                    if (actor->behavior == 0x2C)
                        ActorController_SetBehavior(actor, 0x2D);
                }
                break;
            case 3:
                if (!(actor->flags & 0x1000)) {
                    actor->flags |= 0x1000;
                    actor->colliderGroup.colliders[1].flags |= 4;
                    actor->colliderGroup.colliders[2].flags |= 4;
                    MotionTarget_SetFlag(&actor->colliderGroup.motionTarget,
                                         MOTION_TARGET_UNAVAILABLE);
                }
                break;
            case 4:
                if (actor->flags & 0x1000)
                    actor->flags &= 0xEFFF;
                break;
        }
        count--;
        message++;
    }

    if (actor->flags & 0x1000)
        return 0;

    if (actor->contactCooldown > 0)
        actor->contactCooldown--;
    if (actor->flags & 0x8000)
        Armor_ApplySceneCommands(actor);
    else
        Armor_DispatchTypeUpdate(actor);
    Armor_DispatchBehaviorUpdate(actor);
    ActorController_UpdateAnimation(actor);

    if (actor->flags & 0x40) {
        actor->body.motion.x += actor->recoil.x;
        actor->body.motion.z += actor->recoil.z;
        Armor_Decay(&actor->recoil.x);
        Armor_Decay(&actor->recoil.z);
        if (actor->recoil.x == 0 && actor->recoil.z == 0)
            actor->flags &= 0xFFBF;
    }

    if (actor->flags & 0x60) {
        if (Armor_MovementProbe(&actor->body) == NULL)
            SceneBody_SetMovementProbe(&actor->body, &actor->probeFlags, 0x40, 0x40);
    } else if (Armor_MovementProbe(&actor->body) != NULL) {
        SceneBody_ClearMovementProbe(&actor->body);
    }

    if (Armor_MovementProbe(&actor->body) != NULL) {
        Armor_ResolveMotion(actor->body.movementProbe, &actor->body.position, &actor->body.motion,
                            actor);
    }
    Obj_StepPosition(&actor->body);

    if (Armor_MovementProbe(&actor->body) != NULL) {
        if (actor->probeFlags & 1)
            actor->flags |= 0x10;
        else
            actor->flags &= 0xFFEF;
    } else {
        actor->flags &= 0xFFEF;
    }

    if (Armor_MovementProbe(&actor->body) == NULL) {
        s32 height = Armor_GroundHeight(&actor->body.position);
        actor->body.position.y = height;
        actor->anim.position.y = height;
    }

    Collider_Refresh(&actor->colliderGroup.colliders[1]);
    Collider_Refresh(&actor->colliderGroup.colliders[0]);
    Collider_SetPosition(&actor->colliderGroup.colliders[1], &actor->body.position, 0);
    Collider_SetPosition(&actor->colliderGroup.colliders[2], &actor->body.position, 0);
    Collider_SetPosition(&actor->colliderGroup.colliders[3], &actor->body.position, 0);
    Collider_SetPosition(&actor->colliderGroup.colliders[0], &actor->body.position, 0);
    actor->colliderGroup.colliders[1].direction = actor->heading;
    actor->colliderGroup.colliders[2].direction = actor->heading;

    Armor_UpdateParticle(&actor->looseParticles[0]);
    Armor_UpdateParticle(&actor->looseParticles[1]);
    Armor_UpdateParticle(&actor->facingMarker);
    for (i = 0; i < 9; i++)
        Armor_UpdateParticle(&actor->fragments[i]);
    Armor_StartAccentPaletteFade(actor);
    if (actor->paletteController.update)
        Callback_InvokeActor(&actor->paletteController, actor->paletteController.update);
    SceneEffectPool_Update(&actor->parts, &actor->body.position);

    if (actor->attachment != NULL) {
        actor->attachmentTimer--;
        if (actor->attachmentTimer <= 0) {
            ActorAttachment_ReleaseResource(actor->attachment, 1, (void *)actor->actorId);
            ActorAttachment_ReleaseResource(actor->attachment, 0, (void *)actor->actorId);
            actor->attachment = NULL;
        }
    }
    return 0;
}

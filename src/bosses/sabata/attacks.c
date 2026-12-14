#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "effects/particles/scene_particle_burst_api.h"
#include "scene/motion/scene_actor_charge_offset.h"

void Projectile_InitializeParams(struct Task4E01Params *);

void Projectile_SetFlightParams(struct Task4E01Params *, u16, u16, u8, u32);

void Projectile_SetDamageParams(struct Task4E01Params *, u32, u32, u32, u32, u32);

void Projectile_SetCollisionMask(struct Task4E01Params *, u16);

void Projectile_SetTypeAndElement(struct Task4E01Params *, u32, u32);

s32 Projectile_CreateForOwner(struct Task4E01Params *, s16 *, u32);

static inline s32 ScaleQ12(int x)
{
    if (x >= 0)
        return x >> 12;
    return -(-x >> 12);
}

static inline void SetProjectileOrigin(struct ContactPosition *pos, s32 x, s32 y, s32 z)
{
    pos->x = x;
    pos->y = y;
    pos->z = z;
    pos->pad = 0;
}

static inline u8 ProjectileDirection(struct Sabata *actor)
{
    s32 direction = actor->base.animationFacing8;
    return ((direction + 5) & 7) << 5;
}

void ActorEffect_InitializeOffset(struct Sabata *actor)
{
    struct Sabata *volume = actor;
    struct ContactPosition pos;
    s32 x;
    s32 z;
    u32 angle;
    Projectile_InitializeParams(&actor->projectile);
    if (actor->stage == 2)
        Projectile_SetTypeAndElement(&actor->projectile, 2, 6);
    else
        Projectile_SetTypeAndElement(&actor->projectile, 1, 6);
    Projectile_SetFlightParams(&actor->projectile, 0, 0x3C, ProjectileDirection(volume),
                               0x18);
    Projectile_SetDamageParams(&actor->projectile, 0x10, 2, actor->projectilePower, 0x32,
                               0x28);
    Projectile_SetCollisionSize(&actor->projectile, 0x40, 0x64, 0x40);
    Projectile_SetCollisionMask(&actor->projectile, 0x10);
    SetProjectileOrigin(&pos, volume->base.body.position.x, volume->base.body.position.y + 0xE6, volume->base.body.position.z);
    angle = ProjectileDirection(volume);
    x = gSineTable[(angle + 0x40) & 0xFF];
    z = gSineTable[angle & 0xFF];
    pos.x += ScaleQ12(0xB4 * x);
    pos.z += ScaleQ12(0xB4 * z);
    Projectile_CreateForOwner(&actor->projectile, (s16 *)&pos, 1);
}

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);

s32 SabataPosition_TestPath(void *, void *);

s32 Sabata_TestPlayerInAttackArea(void *);

s32 SpriteComponent_GetCollisionStatus(void *);

int Math_Atan2(int, int);

void ActorEffect_SpawnAtAngle(void *, void *, int);

static inline void SetDirection(struct Sabata *actor, int angle)
{
    actor->base.body.direction = angle;
    {
        s32 d = (actor->base.body.direction + 0x60) >> 6;
        u32 mask = 3;
        mask &= d;
        actor->base.animationFacing4 = mask;
    }
    {
        s32 d = (actor->base.body.direction + 0x70) >> 5;
        u32 mask = 7;
        mask &= d;
        actor->base.animationFacing8 = mask;
    }
}

s32 ActorMovement_CanReachTarget(void *);

s32 SabataImpact_TestForwardPoint(void *);

// confidence=low: alternates aim and projectile states, capped at three impacts

void Sabata_UpdateRepeatedShot(struct Sabata *actor)
{
    struct Sabata *volume = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        if (actor->base.locked)
            SetDirection(actor, actor->base.savedFacing);
        else
            SetDirection(actor, actor->base.playerBearings[0]);
        SceneActors_StartEightDirectionAnimation(actor, &volume->graphics, &volume->animationResource,
                                                 0x134, 1, 1, 1);
        volume->impactCount = 0;
        Sabata_SetFlags(actor, 0x400004);
    }
    switch (actor->base.reactionPhase) {
        case 0:
            if (actor->base.reactionTimer == 0 && ActorMovement_CanReachTarget(volume) == 1)
                SetDirection(actor, actor->base.playerBearings[0]);
            actor->base.reactionTimer++;
            SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                     &volume->animationResource, 0x134, 1, 1, 1);
            if (actor->base.animationFinished) {
                actor->base.reactionPhase = 1;
                actor->base.reactionTimer = 0;
            }
            break;
        case 1:
            SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                     &volume->animationResource, 0x139, 1, 1, 1);
            if (actor->base.reactionTimer == 0)
                goto increment;
            if (actor->base.reactionTimer > 10) {
                s32 result = SabataImpact_TestForwardPoint(actor);
                if (result) {
                    u32 phase = 2;
                    actor->base.reactionPhase = phase;
                    actor->base.reactionTimer = 0;
                    ActorEffect_InitializeOffset(volume);
                } else {
                    actor->base.actionFinished = 1;
                    actor->base.reactionPhase = 3;
                    actor->base.reactionTimer = result;
                }
            } else {
            increment:
                actor->base.reactionTimer++;
            }
            break;
        case 2:
            if (++actor->base.reactionTimer == 1)
                SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                         &volume->animationResource, 0x13E, 1, 1, 1);
            else if (actor->base.reactionTimer > 1) {
                if (++volume->impactCount > 3) {
                    actor->base.actionFinished = 1;
                    volume->impactCount = 3;
                    actor->base.reactionPhase = 3;
                    actor->base.reactionTimer = 0;
                } else {
                    actor->base.reactionPhase = 0;
                    actor->base.reactionTimer = 0;
                }
            }
            break;
        case 3:
            if (actor->base.reactionTimer == 0)
                SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                         &volume->animationResource, 0xF4, 1, 1, 1);
            actor->base.reactionTimer++;
            break;
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate))
        volume->impactCount = 0;
    else
        Sabata_SetFlags(actor, 0x40);
}

// confidence=low: pursues a destination while spawning a rotating effect

void Sabata_UpdatePursuitSpin(struct Sabata *actor, s32 elapsed)
{
    struct Sabata *volume = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        SetDirection(actor, actor->base.playerBearings[0]);
        SceneActors_StartEightDirectionAnimation(actor, &actor->graphics, &actor->animationResource,
                                                 0x134, 1, 1, 4);
        if (actor->movementMode == 3)
            ProximityVolume_TranslateBounds(&actor->route, &actor->base.body.position);
        else if (actor->movementMode == 1)
            ProximityVolume_TranslateBounds(&actor->route, &actor->base.body.position);
        Sabata_SetFlags(actor, 0x400004);
        volume->impactCount = 0;
        Sound_PlaySong(0x2E9);
    }
    if (volume->movementMode == 3) {
        int result = SabataPosition_TestPath(volume, &volume->movementTarget);
        if (!result)
            volume->movementMode = result;
    } else if (volume->movementMode == 1) {
        int result = Sabata_TestPlayerInAttackArea(volume);
        if (!result)
            volume->movementMode = result;
    }
    switch (actor->base.reactionPhase) {
        case 0:
            Sabata_SetFlags(actor, 0x400000);
            if (actor->base.reactionTimer == 0)
                SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                         &volume->animationResource, 0x134, 1, 1, 4);
            if (++actor->base.reactionTimer > 20) {
                actor->base.reactionPhase = 1;
                actor->base.reactionTimer = 0;
            }
            break;
        case 1:
            Sabata_SetFlags(actor, 0x100000);
            if (SpriteComponent_GetCollisionStatus(volume->spinEffect) && !volume->impactCount) {
                volume->impactCount++;
                Sound_PlaySong(0x2E7);
            }
            if (!(elapsed & 3)) {
                struct ContactPosition a, b;
                a.x = 0;
                a.y = 0;
                a.z = 0;
                b.x = 0x20;
                b.y = 0;
                b.z = 0x20;
                SceneParticleBurst_CreateWithPause(&actor->base.body.position,
                                                   &a, &b, 1, 2, 4);
            }
            if (volume->movementMode == 1 || volume->movementMode == 3) {
                int speed = 5;
                int dx = volume->route.waypoint.x - actor->base.body.position.x;
                int dz = volume->route.waypoint.z - actor->base.body.position.z;
                if (dx * dx + dz * dz <= 25) {
                    actor->base.body.motion.x = dx;
                    actor->base.body.motion.z = dz;
                    volume->targetReached = 1;
                } else {
                    int angle = Math_Atan2(dx, dz) & 0xE0;
                    actor->base.body.motion.x = ScaleQ12(gSineTable[(angle + 0x40) & 255] * speed);
                    actor->base.body.motion.z = ScaleQ12(gSineTable[angle] * speed);
                }
            }
            actor->base.reactionTimer = (actor->base.reactionTimer + 16) & 255;
            ActorEffect_SpawnAtAngle(volume->spinEffect, &actor->base.body.position, actor->base.reactionTimer);
            SetDirection(actor, actor->base.reactionTimer + 15);
            SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                     &volume->animationResource, 0x13E, 1, 1, 1);
            if (elapsed > 96) {
                actor->base.reactionPhase = 2;
                actor->base.reactionTimer = 0;
            }
            if (elapsed <= 31)
                Sabata_SetFlags(actor, 0x400000);
            break;
        case 2:
            volume->impactCount = 0;
            actor->base.actionFinished = 1;
            SetDirection(actor, actor->base.playerBearings[0]);
            SceneActors_StartEightDirectionAnimation(actor, &volume->graphics,
                                                     &volume->animationResource, 0x134, 1, 1, 4);
            break;
    }
    Sabata_SetFlags(actor, 0x40);
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

void Sabata_SpawnImpactDebris(void *, int);

void Sabata_ConfigureAttackCollider(void *, int, int, int);

void SceneActors_SetParticleControlMode(struct Sabata *, int);

// confidence=low: decays impact speed, then plays a recovery animation

void Sabata_UpdateImpactSlide(struct Sabata *actor)
{
    struct Sabata *volume = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(actor, &actor->graphics, &actor->animationResource,
                                              0x114, 1, 1, 4);
        actor->base.reactionPhase = 0;
        actor->base.reactionTimer = 0;
        Sabata_SpawnImpactDebris(actor, actor->hitDirection);
        Sabata_ConfigureAttackCollider(actor, 128, ((u8)actor->base.players[0]->unk2D + 128) & 255, 16);
        SceneActors_SetParticleControlMode(actor, 30);
        Sound_PlaySong(0x50D);
    }
    Sabata_SetFlags(actor, 0x400004);
    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate)) {
        switch (actor->base.reactionPhase) {
            case 0:
                if (actor->hitSpeed) {
                    u32 angle = actor->hitDirection;
                    actor->base.body.motion.x = ScaleQ12(gSineTable[(angle + 64) & 255] * actor->hitSpeed);
                    actor->base.body.motion.z = ScaleQ12(gSineTable[angle] * volume->hitSpeed);
                    if (volume->lightHit)
                        volume->hitSpeed = (volume->hitSpeed * 3) >> 2;
                    else
                        volume->hitSpeed = (volume->hitSpeed * 3) >> 3;
                } else {
                    actor->hitSpeed = 0;
                    SceneActors_StartDirectionalAnimation(actor, &actor->graphics,
                                                          &actor->animationResource, 0x116, 1, 1, 1);
                    if (actor->base.animationFinished) {
                        Sound_PlaySong(0x53E);
                        actor->base.reactionPhase = 1;
                        actor->base.reactionTimer = 0;
                    }
                }
                break;
            case 1:
                actor->base.actionFinished = 1;
                break;
        }
    }
}

void SceneActors_ConfigureEffect(void *, unsigned, int, int);

static inline void StartTimedAnimation(struct Sabata *actor, struct AnimSprite *animation,
                                       struct AnimSpriteResource *resource,
                                       s32 sequence)
{
    u16 id = sequence;
    SceneActors_StartEightDirectionAnimation(actor, animation, resource, id, 3, 1, 4);
}

static inline void UpdateSequence(struct Sabata *actor, u32 complete)
{
    if (complete == 0) {
        if (actor->base.reactionTimer == 0) {
            StartTimedAnimation(actor, &actor->graphics, &actor->animationResource, 0x148);
        }
        actor->base.reactionTimer++;
        if (actor->base.reactionTimer > 0xB4) {
            actor->base.actionFinished = 1;
            actor->base.reactionPhase = 1;
            actor->base.reactionTimer = complete;
        } else if (actor->base.reactionTimer <= 7)
            Sabata_SetFlags(actor, 4);
    }
}

void ActorEffect_UpdateTimedSequence(struct Sabata *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        actor->base.reactionPhase = 0;
        actor->base.reactionTimer = 0;
        Sound_PlaySong(0x57A);
        Sound_PlaySong(0x13C);
        SceneActors_ConfigureEffect(actor, 5, 0xB4, 0xB4);
    }
    Sabata_SetFlags(actor, 0x400040);
    if ((u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate) == 0)
        UpdateSequence(actor, actor->base.reactionPhase);
}

u8 *TerrainModifiers_FindCellOverride(u32, int);

static inline int TerrainHeight(struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    u32 cell;
    u8 *data;
    u32 shape, flags, height;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = ((struct EngineMap *)gTerrainMap)->rows[z] + x;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = ((struct EngineMap *)gTerrainMap);
        u32 offset = cell * 4 + 12;
        data = map->cells + offset;
    }
    flags = *data;
    shape = flags >> 4;
    {
        u32 mask = 15;
        mask &= flags;
        height = mask << 8;
    }
    switch (shape) {
        case 1:
            height -= *(u8 *)&position->z;
            break;
        case 2:
            height -= *(u8 *)&position->x;
            break;
    }
    return height;
}

// confidence=low: decays impact velocity and height before landing animations

void Sabata_UpdateKnockbackLanding(struct Sabata *actor, s32 elapsed)
{
    struct Sabata *volume = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        SetDirection(actor, actor->hitDirection + 128);
        SceneActors_StartDirectionalAnimation(actor, &actor->graphics, &actor->animationResource,
                                              0x114, 1, 1, 4);
        if (actor->attackFlags & 1)
            Sound_PlaySong(0x542);
        else
            Sound_PlaySong(0x53D);
        volume->attackFlags &= ~1;
        actor->base.reactionPhase = 0;
        actor->base.reactionTimer = 0;
        volume->height = 300;
    }
    Sabata_SetFlags(actor, 0x400004);
    switch (actor->base.reactionPhase) {
        case 0:
            if (elapsed > 3) {
                SceneActors_StartDirectionalAnimation(actor, &volume->graphics,
                                                      &volume->animationResource, 0x11A, 1, 1, 4);
                actor->base.reactionPhase = 1;
                actor->base.reactionTimer = 0;
            }
            break;
        case 1:
            SceneActor_SetChargeOffset(volume->hitDirection,
                                       &actor->base.body.motion, volume->hitSpeed);
            actor->base.body.position.y = volume->height + TerrainHeight(&actor->base.body.position);
            volume->hitSpeed = (volume->hitSpeed * 3) >> 2;
            if (elapsed > 3) {
                if (volume->height >= elapsed * 8)
                    volume->height -= elapsed * 8;
                else
                    volume->height = 0;
            }
            if (volume->hitSpeed <= 19 && volume->height == 0) {
                Sound_PlaySong(0x2A8);
                actor->base.reactionPhase = 2;
                actor->base.reactionTimer = 0;
                SceneActors_StartDirectionalAnimation(actor, &volume->graphics,
                                                      &volume->animationResource, 0x11C, 2, 1, 4);
            }
            break;
        case 2:
            if (++actor->base.reactionTimer > 19) {
                u32 phase = 3;
                actor->base.reactionPhase = phase;
                actor->base.reactionTimer = 0;
            }
            break;
        case 3:
            if (actor->base.reactionTimer == 0) {
                SceneActors_StartDirectionalAnimation(actor, &volume->graphics,
                                                      &volume->animationResource, 0x11E, 2, 1, 4);
                actor->base.reactionTimer++;
            }
            if (actor->base.animationFinished) {
                actor->base.actionFinished = 1;
                actor->base.reactionPhase = 4;
                actor->base.reactionTimer = 0;
            }
            break;
        case 4:
            return;
    }
    Sabata_SetFlags(actor, 1);
}

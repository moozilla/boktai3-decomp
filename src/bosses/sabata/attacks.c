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

static inline u8 ProjectileDirection(struct Sabata *sabata)
{
    s32 direction = sabata->base.animationFacing8;
    return ((direction + 5) & 7) << 5;
}

void Sabata_FireProjectile(struct Sabata *sabata)
{
    struct Sabata *volume = sabata;
    struct ContactPosition pos;
    s32 x;
    s32 z;
    u32 angle;
    Projectile_InitializeParams(&sabata->projectile);
    if (sabata->stage == 2)
        Projectile_SetTypeAndElement(&sabata->projectile, 2, 6);
    else
        Projectile_SetTypeAndElement(&sabata->projectile, 1, 6);
    Projectile_SetFlightParams(&sabata->projectile, 0, 0x3C, ProjectileDirection(volume),
                               0x18);
    Projectile_SetDamageParams(&sabata->projectile, 0x10, 2, sabata->projectilePower, 0x32,
                               0x28);
    Projectile_SetCollisionSize(&sabata->projectile, 0x40, 0x64, 0x40);
    Projectile_SetCollisionMask(&sabata->projectile, 0x10);
    SetProjectileOrigin(&pos, volume->base.body.position.x, volume->base.body.position.y + 0xE6, volume->base.body.position.z);
    angle = ProjectileDirection(volume);
    x = gSineTable[(angle + 0x40) & 0xFF];
    z = gSineTable[angle & 0xFF];
    pos.x += ScaleQ12(0xB4 * x);
    pos.z += ScaleQ12(0xB4 * z);
    Projectile_CreateForOwner(&sabata->projectile, (s16 *)&pos, 1);
}

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);

s32 Sabata_RouteTo(void *, void *);

s32 Sabata_RouteToPlayer(void *);

s32 SpriteComponent_GetCollisionStatus(void *);

int Math_Atan2(int, int);

void Sabata_PlaceSpinEffect(void *, void *, int);

static inline void SetDirection(struct Sabata *sabata, int angle)
{
    sabata->base.body.direction = angle;
    {
        s32 d = (sabata->base.body.direction + 0x60) >> 6;
        u32 mask = 3;
        mask &= d;
        sabata->base.animationFacing4 = mask;
    }
    {
        s32 d = (sabata->base.body.direction + 0x70) >> 5;
        u32 mask = 7;
        mask &= d;
        sabata->base.animationFacing8 = mask;
    }
}

s32 Sabata_CanSeePlayer(void *);

s32 Sabata_IsPathClearAhead(void *);

// confidence=low: alternates aim and projectile states, capped at three impacts

void SabataMove_Shoot(struct Sabata *sabata)
{
    struct Sabata *volume = sabata;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        if (sabata->base.locked)
            SetDirection(sabata, sabata->base.savedFacing);
        else
            SetDirection(sabata, sabata->base.playerBearings[0]);
        SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics, &volume->animationResource,
                                                 0x134, 1, 1, 1);
        volume->impactCount = 0;
        Sabata_SetFlags(sabata, 0x400004);
    }
    switch (sabata->base.reactionPhase) {
        case 0:
            if (sabata->base.reactionTimer == 0 && Sabata_CanSeePlayer(volume) == 1)
                SetDirection(sabata, sabata->base.playerBearings[0]);
            sabata->base.reactionTimer++;
            SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                     &volume->animationResource, 0x134, 1, 1, 1);
            if (sabata->base.animationFinished) {
                sabata->base.reactionPhase = 1;
                sabata->base.reactionTimer = 0;
            }
            break;
        case 1:
            SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                     &volume->animationResource, 0x139, 1, 1, 1);
            if (sabata->base.reactionTimer == 0)
                goto increment;
            if (sabata->base.reactionTimer > 10) {
                s32 result = Sabata_IsPathClearAhead(sabata);
                if (result) {
                    u32 phase = 2;
                    sabata->base.reactionPhase = phase;
                    sabata->base.reactionTimer = 0;
                    Sabata_FireProjectile(volume);
                } else {
                    sabata->base.actionFinished = 1;
                    sabata->base.reactionPhase = 3;
                    sabata->base.reactionTimer = result;
                }
            } else {
            increment:
                sabata->base.reactionTimer++;
            }
            break;
        case 2:
            if (++sabata->base.reactionTimer == 1)
                SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                         &volume->animationResource, 0x13E, 1, 1, 1);
            else if (sabata->base.reactionTimer > 1) {
                if (++volume->impactCount > 3) {
                    sabata->base.actionFinished = 1;
                    volume->impactCount = 3;
                    sabata->base.reactionPhase = 3;
                    sabata->base.reactionTimer = 0;
                } else {
                    sabata->base.reactionPhase = 0;
                    sabata->base.reactionTimer = 0;
                }
            }
            break;
        case 3:
            if (sabata->base.reactionTimer == 0)
                SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                         &volume->animationResource, 0xF4, 1, 1, 1);
            sabata->base.reactionTimer++;
            break;
    }
    if ((u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate))
        volume->impactCount = 0;
    else
        Sabata_SetFlags(sabata, 0x40);
}

// confidence=low: pursues a destination while spawning a rotating effect

void SabataMove_Spin(struct Sabata *sabata, s32 elapsed)
{
    struct Sabata *volume = sabata;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SetDirection(sabata, sabata->base.playerBearings[0]);
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                                 0x134, 1, 1, 4);
        if (sabata->movementMode == SABATA_MOVEMENT_ROUTE)
            ProximityVolume_TranslateBounds(&sabata->route, &sabata->base.body.position);
        else if (sabata->movementMode == SABATA_MOVEMENT_CHASE)
            ProximityVolume_TranslateBounds(&sabata->route, &sabata->base.body.position);
        Sabata_SetFlags(sabata, 0x400004);
        volume->impactCount = 0;
        Sound_PlaySong(0x2E9);
    }
    if (volume->movementMode == SABATA_MOVEMENT_ROUTE) {
        int result = Sabata_RouteTo(volume, &volume->movementTarget);
        if (!result)
            volume->movementMode = result;
    } else if (volume->movementMode == SABATA_MOVEMENT_CHASE) {
        int result = Sabata_RouteToPlayer(volume);
        if (!result)
            volume->movementMode = result;
    }
    switch (sabata->base.reactionPhase) {
        case 0:
            Sabata_SetFlags(sabata, 0x400000);
            if (sabata->base.reactionTimer == 0)
                SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                         &volume->animationResource, 0x134, 1, 1, 4);
            if (++sabata->base.reactionTimer > 20) {
                sabata->base.reactionPhase = 1;
                sabata->base.reactionTimer = 0;
            }
            break;
        case 1:
            Sabata_SetFlags(sabata, 0x100000);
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
                SceneParticleBurst_CreateWithPause(&sabata->base.body.position,
                                                   &a, &b, 1, 2, 4);
            }
            if (volume->movementMode == 1 || volume->movementMode == SABATA_MOVEMENT_ROUTE) {
                int speed = 5;
                int dx = volume->route.waypoint.x - sabata->base.body.position.x;
                int dz = volume->route.waypoint.z - sabata->base.body.position.z;
                if (dx * dx + dz * dz <= 25) {
                    sabata->base.body.motion.x = dx;
                    sabata->base.body.motion.z = dz;
                    volume->targetReached = 1;
                } else {
                    int angle = Math_Atan2(dx, dz) & 0xE0;
                    sabata->base.body.motion.x = ScaleQ12(gSineTable[(angle + 0x40) & 255] * speed);
                    sabata->base.body.motion.z = ScaleQ12(gSineTable[angle] * speed);
                }
            }
            sabata->base.reactionTimer = (sabata->base.reactionTimer + 16) & 255;
            Sabata_PlaceSpinEffect(volume->spinEffect, &sabata->base.body.position, sabata->base.reactionTimer);
            SetDirection(sabata, sabata->base.reactionTimer + 15);
            SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                     &volume->animationResource, 0x13E, 1, 1, 1);
            if (elapsed > 96) {
                sabata->base.reactionPhase = 2;
                sabata->base.reactionTimer = 0;
            }
            if (elapsed <= 31)
                Sabata_SetFlags(sabata, 0x400000);
            break;
        case 2:
            volume->impactCount = 0;
            sabata->base.actionFinished = 1;
            SetDirection(sabata, sabata->base.playerBearings[0]);
            SceneActors_StartEightDirectionAnimation(sabata, &volume->graphics,
                                                     &volume->animationResource, 0x134, 1, 1, 4);
            break;
    }
    Sabata_SetFlags(sabata, 0x40);
    Callback_InvokeActor(sabata, sabata->base.actionTryUpdate);
}

void Sabata_SpawnImpactDebris(void *, int);

void Sabata_ConfigureAttackCollider(void *, int, int, int);

void Sabata_ShakeCamera(struct Sabata *, int);

// confidence=low: decays impact speed, then plays a recovery animation

void SabataMove_Stagger(struct Sabata *sabata)
{
    struct Sabata *volume = sabata;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                              0x114, 1, 1, 4);
        sabata->base.reactionPhase = 0;
        sabata->base.reactionTimer = 0;
        Sabata_SpawnImpactDebris(sabata, sabata->hitDirection);
        Sabata_ConfigureAttackCollider(
            sabata, 128, ((u8)sabata->base.players[0]->body.direction + 128) & 255, 16);
        Sabata_ShakeCamera(sabata, 30);
        Sound_PlaySong(0x50D);
    }
    Sabata_SetFlags(sabata, 0x400004);
    if (!(u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate)) {
        switch (sabata->base.reactionPhase) {
            case 0:
                if (sabata->hitSpeed) {
                    u32 angle = sabata->hitDirection;
                    sabata->base.body.motion.x = ScaleQ12(gSineTable[(angle + 64) & 255] * sabata->hitSpeed);
                    sabata->base.body.motion.z = ScaleQ12(gSineTable[angle] * volume->hitSpeed);
                    if (volume->lightHit)
                        volume->hitSpeed = (volume->hitSpeed * 3) >> 2;
                    else
                        volume->hitSpeed = (volume->hitSpeed * 3) >> 3;
                } else {
                    sabata->hitSpeed = 0;
                    SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics,
                                                          &sabata->animationResource, 0x116, 1, 1, 1);
                    if (sabata->base.animationFinished) {
                        Sound_PlaySong(0x53E);
                        sabata->base.reactionPhase = 1;
                        sabata->base.reactionTimer = 0;
                    }
                }
                break;
            case 1:
                sabata->base.actionFinished = 1;
                break;
        }
    }
}

void SceneActors_ConfigureEffect(void *, unsigned, int, int);

static inline void StartTimedAnimation(struct Sabata *sabata, struct AnimSprite *animation,
                                       struct AnimSpriteResource *resource,
                                       s32 sequence)
{
    u16 id = sequence;
    SceneActors_StartEightDirectionAnimation(sabata, animation, resource, id, 3, 1, 4);
}

static inline void UpdateSequence(struct Sabata *sabata, u32 complete)
{
    if (complete == 0) {
        if (sabata->base.reactionTimer == 0) {
            StartTimedAnimation(sabata, &sabata->graphics, &sabata->animationResource, 0x148);
        }
        sabata->base.reactionTimer++;
        if (sabata->base.reactionTimer > 0xB4) {
            sabata->base.actionFinished = 1;
            sabata->base.reactionPhase = 1;
            sabata->base.reactionTimer = complete;
        } else if (sabata->base.reactionTimer <= 7)
            Sabata_SetFlags(sabata, 4);
    }
}

void SabataMove_Dazed(struct Sabata *sabata)
{
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        sabata->base.reactionPhase = 0;
        sabata->base.reactionTimer = 0;
        Sound_PlaySong(0x57A);
        Sound_PlaySong(0x13C);
        SceneActors_ConfigureEffect(sabata, 5, 0xB4, 0xB4);
    }
    Sabata_SetFlags(sabata, 0x400040);
    if ((u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate) == 0)
        UpdateSequence(sabata, sabata->base.reactionPhase);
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

void SabataMove_Knockback(struct Sabata *sabata, s32 elapsed)
{
    struct Sabata *volume = sabata;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SetDirection(sabata, sabata->hitDirection + 128);
        SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                              0x114, 1, 1, 4);
        if (sabata->attackFlags & 1)
            Sound_PlaySong(0x542);
        else
            Sound_PlaySong(0x53D);
        volume->attackFlags &= ~1;
        sabata->base.reactionPhase = 0;
        sabata->base.reactionTimer = 0;
        volume->height = 300;
    }
    Sabata_SetFlags(sabata, 0x400004);
    switch (sabata->base.reactionPhase) {
        case 0:
            if (elapsed > 3) {
                SceneActors_StartDirectionalAnimation(sabata, &volume->graphics,
                                                      &volume->animationResource, 0x11A, 1, 1, 4);
                sabata->base.reactionPhase = 1;
                sabata->base.reactionTimer = 0;
            }
            break;
        case 1:
            SceneActor_SetChargeOffset(volume->hitDirection,
                                       &sabata->base.body.motion, volume->hitSpeed);
            sabata->base.body.position.y = volume->height + TerrainHeight(&sabata->base.body.position);
            volume->hitSpeed = (volume->hitSpeed * 3) >> 2;
            if (elapsed > 3) {
                if (volume->height >= elapsed * 8)
                    volume->height -= elapsed * 8;
                else
                    volume->height = 0;
            }
            if (volume->hitSpeed <= 19 && volume->height == 0) {
                Sound_PlaySong(0x2A8);
                sabata->base.reactionPhase = 2;
                sabata->base.reactionTimer = 0;
                SceneActors_StartDirectionalAnimation(sabata, &volume->graphics,
                                                      &volume->animationResource, 0x11C, 2, 1, 4);
            }
            break;
        case 2:
            if (++sabata->base.reactionTimer > 19) {
                u32 phase = 3;
                sabata->base.reactionPhase = phase;
                sabata->base.reactionTimer = 0;
            }
            break;
        case 3:
            if (sabata->base.reactionTimer == 0) {
                SceneActors_StartDirectionalAnimation(sabata, &volume->graphics,
                                                      &volume->animationResource, 0x11E, 2, 1, 4);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished) {
                sabata->base.actionFinished = 1;
                sabata->base.reactionPhase = 4;
                sabata->base.reactionTimer = 0;
            }
            break;
        case 4:
            return;
    }
    Sabata_SetFlags(sabata, 1);
}

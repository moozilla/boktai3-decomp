#include "bosses/sabata/sabata_reactions.h"

static inline u16 RandomSample(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u16 *)(gRandomIndex * 2 + (u32)gRandomTable);
}

void SabataMove_Bitten(struct Sabata *sabata)
{
    u32 flags;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics,
                                              &sabata->animationResource, 0x114, 1, 1, 4);
        sabata->shakeStrength = 6;
    }
    if (sabata->shakeStrength) {
        s32 random = RandomSample();
        sabata->shakeAngle = random >> 8;
        sabata->shakeStrength--;
        flags = 0x20000;
        sabata->base.actionFlags |= flags;
    }
    flags = 0x400005;
    sabata->base.actionFlags |= flags;
    sabata->base.actionFlags |= 0x40;
    Callback_InvokeActor(sabata, sabata->base.actionTryUpdate);
}

static inline s32 ScaleMovement(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

void SabataMove_HitRecoil(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    u32 one;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics,
                                              &sabata->animationResource, 0x11a, 1, 1, 4);
        sabata->base.actionFlags |= 1;
    }
    switch (sabata->base.reactionPhase) {
        case 0:
            if (sabata->hitSpeed) {
                u32 angle = sabata->hitDirection;
                sabata->base.body.motion.x =
                    ScaleMovement(gSineTable[(angle + 64) & 255] * sabata->hitSpeed);
                sabata->base.body.motion.z = ScaleMovement(gSineTable[angle] * actor->hitSpeed);
                actor->hitSpeed = (actor->hitSpeed * 3) >> 3;
                one = 1;
                sabata->base.actionFlags |= one;
            } else {
                sabata->hitSpeed = 0;
                SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics,
                                                      &sabata->animationResource, 0x11c, 1, 1,
                                                      1);
                if (sabata->base.animationFinished)
                    SceneActors_StartDirectionalAnimation(sabata, &sabata->graphics,
                                                          &sabata->animationResource, 0x11e, 1,
                                                          1, 1);
            }
            /* Fall through while the movement animation settles. */
        case 1:
            ++sabata->base.reactionTimer;
            if (sabata->base.animationFinished || sabata->base.reactionTimer > 30) {
                SceneActors_StartEightDirectionAnimation(sabata, &actor->graphics,
                                                         &actor->animationResource, 0xf4, 1, 1, 1);
                Sabata_EnterMovePhase(sabata, 2);
            }
            break;
        case 2:
            sabata->base.actionFinished = 1;
            break;
    }
}

void SabataMove_Defeat(struct Sabata *sabata)
{
    u32 mask;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        Sabata_EnterMovePhase(sabata, 0);
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                                 0x114, 2, 1, 4);
        Sound_PlaySong(0x2EB);
        SceneSteeringActor_RequestRemovalAll();
    }
    switch (sabata->base.reactionPhase) {
        case 0:
            if (++sabata->base.reactionTimer > 15 && !Player_IsSlotInActionTwelveOrThirtyEight(0)) {
                SceneActors_RunFirstEventScript(sabata, &sabata->graphics.position);
                Sabata_EnterMovePhase(sabata, 1);
            }
            break;
        case 1:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics,
                                                         &sabata->animationResource, 0x148, 2, 1, 4);
                Anim_SetFrameDurationScale(&sabata->graphics, 0x100);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished) {
                Sabata_EnterMovePhase(sabata, 2);
            }
            break;
        case 2:
            if (sabata->graphics.status & 2) {
                Sabata_EnterMovePhase(sabata, 3);
                SceneActors_RunSecondEventScript(sabata, &sabata->graphics.position);
            }
            break;
    }
    mask = 0xD;
    sabata->base.actionFlags |= mask;
}

static inline void Sabata_SetReactionDirection(struct Sabata *sabata, int angle)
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

static inline s32 ScaleCoordinate(s32 value)
{
    return value >= 0 ? (s16)(value >> 12) : -(s16)((-value) >> 12);
}

static inline int TerrainHeight(struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    u32 cell;
    u8 *data;
    u32 shape, flags, height;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = gTerrainMap;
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

static inline void SetVelocity(struct ContactPosition *velocity, u32 angle, s32 speed)
{
    s32 x = ScaleCoordinate(gSineTable[(angle + 64) & 255] * speed);
    velocity->x = x;
    velocity->y = 0;
    velocity->z = ScaleCoordinate(gSineTable[angle & 255] * speed);
}

static inline void Sabata_SetPalette(struct Sabata *sabata, u32 mode, u32 shift)
{
    sabata->paletteMode = mode;
    sabata->paletteShift = shift;
    sabata->paletteTimer = 0;
    sabata->graphics.palette = sabata->blendPalette;
}

static inline void AddPosition(struct ContactPosition *out, struct SceneActorBody *a,
                               struct ContactPosition *b)
{
    out->x = b->x + a->position.x;
    out->y = a->position.y + b->y;
    out->z = b->z + a->position.z;
}

static inline void SetHorizontalVelocity(struct Sabata *sabata, u32 angle, s32 speed)
{
    sabata->base.body.motion.x = ScaleCoordinate(gSineTable[(angle + 64) & 255] * speed);
    sabata->base.body.motion.z = ScaleCoordinate(gSineTable[angle & 255] * speed);
}

static inline void FinishLunge(struct Sabata *sabata, void *callback, u8 phase)
{
    Sabata_EnterMove(sabata, callback, phase);
    sabata->base.actionFinished = 1;
}

static inline int HeightInvalid(u32 difference, u32 limit)
{
    return difference > limit;
}

void SabataMove_Dash(struct Sabata *sabata)
{
    bool32 reached = FALSE;
    struct Sabata *actor = sabata;
    int dx, dz, angle;
    int speed;
    u32 mask;
    int radiusSquared;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        ProximityVolume_TranslateBounds(&sabata->route, &sabata->base.body.position);
        actor->targetReached = 0;
        if (actor->attackFlags & SABATA_ATTACK_HAZARD_RUN)
            Sound_PlaySong(0x540);
        actor->attackFlags &= ~SABATA_ATTACK_HAZARD_RUN;
    }
    if (actor->movementMode == SABATA_MOVEMENT_CHASE)
        Sabata_RouteToPlayer(actor);
    else if (actor->movementMode == SABATA_MOVEMENT_ROUTE)
        Sabata_RouteTo(actor, &actor->movementTarget);
    mask = 0x480004;
    sabata->base.actionFlags |= mask;
    if (sabata->base.reactionTimer == 8)
        Sound_PlaySong(0x344);
    if (++sabata->base.reactionTimer > 15) {
        u32 mask = ~0x50010;
        sabata->base.actionFlags &= mask;
        FinishLunge(sabata, SabataMove_Stand, 1);
        return;
    }
    if ((sabata->base.reactionTimer - 5) <= 7) {
        u32 mask = 0x10010;
        sabata->base.actionFlags |= mask;
    } else {
        u32 mask = 0x50000;
        sabata->base.actionFlags |= mask;
    }
    if (sabata->base.reactionTimer > 7)
        Sabata_SetPalette(actor, 1, 5);
    radiusSquared = 2500;
    speed = 32;
    dx = actor->route.waypoint.x - sabata->base.body.position.x;
    dz = actor->route.waypoint.z - sabata->base.body.position.z;
    angle = Math_Atan2(dx, dz) & 0xE0;
    if (dx * dx + dz * dz <= radiusSquared) {
        reached = TRUE;
    } else {
        struct SceneActorBody *base = &actor->base.body;
        struct ContactPosition position;
        SetVelocity(&position, angle, speed);
        AddPosition(&position, base, &position);
        reached = HeightInvalid(TerrainHeight(&position) - actor->floorHeight + 511, 766);
    }

    if (reached) {
        sabata->base.body.motion.x = dx;
        sabata->base.body.motion.z = dz;
        actor->targetReached = TRUE;
        SceneActors_StartEightDirectionAnimation(sabata, &actor->graphics,
                                                 &actor->animationResource, 0xF4, 1, 1, 4);
    } else {
        SetHorizontalVelocity(sabata, angle, speed);
        Sabata_SetReactionDirection(sabata, angle);
        SceneActors_StartEightDirectionAnimation(sabata, &actor->graphics,
                                                 &actor->animationResource, 0xF9, 1, 1, 4);
    }
}

void SabataMove_Emote(struct Sabata *sabata, s32 tick)
{
    u32 mask;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        Sabata_SetReactionDirection(sabata, sabata->base.playerBearings[0]);
        mask = 0x400004;
        sabata->base.actionFlags |= mask;
    }
    SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                             0xF4, 1, 1, 4);
    if (tick == 1) {
        if (sabata->base.actionPhase == 6)
            Sabata_ShowEmote(sabata, 3);
        else
            Sabata_ShowEmote(sabata, 1);
    }
    if (tick > 30)
        sabata->base.actionFinished = 1;
    if (!(u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate)) {
        u32 mask = 0x40;
        sabata->base.actionFlags |= mask;
    }
}

void SabataMove_Emote2(struct Sabata *sabata, s32 tick)
{
    u32 mask;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        Sabata_ShowEmote(sabata, 2);
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource,
                                                 0xF4, 1, 1, 4);
        mask = 0x400004;
        sabata->base.actionFlags |= mask;
    }
    if (tick > 30)
        sabata->base.actionFinished = 1;
    if (!(u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate)) {
        u32 mask = 0x40;
        sabata->base.actionFlags |= mask;
    }
}

static inline u16 FourWay(u16 angle)
{
    return ((angle + 0x60) >> 6) & 3;
}

static inline u16 EightWay(u16 angle)
{
    return ((angle + 0x70) >> 5) & 7;
}

static inline void Sabata_SetDirection(struct Sabata *sabata, u32 heading)
{
    sabata->base.body.direction = heading;
    sabata->base.animationFacing4 = FourWay(sabata->base.body.direction);
    sabata->base.animationFacing8 = EightWay(sabata->base.body.direction);
}

void SabataMove_Summon(struct Sabata *sabata)
{
    struct Sabata *boss = sabata;
    u32 mask;
    u8 paletteShift;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        boss->impactCount = 0;
        Sabata_EnterMovePhase(sabata, 0);
    }
    mask = 0x400004;
    sabata->base.actionFlags |= mask;
    switch (sabata->base.reactionPhase) {
        case 0: {
            u32 zero = sabata->base.reactionTimer;
            if (!zero) {
                Sabata_SetDirection(sabata, 32);
                SceneActors_StartEightDirectionAnimation(sabata, &boss->graphics,
                                                         &boss->animationResource, 0xF4, 1, 1, 4);
                Sound_PlaySong(0x2E4);
                Sound_PlaySong(0x1A8);
                paletteShift = 5;
                boss->paletteMode = 3;
                boss->paletteShift = paletteShift;
                boss->paletteTimer = zero;
                boss->graphics.palette = boss->blendPalette;
            }
            if ((++sabata->base.reactionTimer) > 8) {
                Sabata_EnterMovePhase(sabata, 1);
            }
            break;
        }

        case 1:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(sabata, &boss->graphics,
                                                     &boss->animationResource, 0x12B, 2, 4);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished == 1) {
                Sabata_EnterMovePhase(sabata, 2);
            }
            break;

        case 2:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(sabata, &boss->graphics,
                                                     &boss->animationResource, 0x12D, 2, 4);
                Sabata_SpawnBobbingFormation(sabata);
            }
            if (sabata->base.reactionTimer > 30) {
                Sabata_EnterMovePhase(sabata, 3);
            } else
                sabata->base.reactionTimer++;
            break;

        case 3:
            if (!sabata->base.reactionTimer)
                SceneActors_StartUnmirroredAnimation(sabata, &boss->graphics,
                                                     &boss->animationResource, 0x12F, 2, 4);
            if ((++sabata->base.reactionTimer) > 30) {
                Sabata_EnterMovePhase(sabata, 4);
            }
            break;

        case 4:
            if (!sabata->base.reactionTimer) {
                Sabata_SetDirection(sabata, 0);
                SceneActors_StartEightDirectionAnimation(sabata, &boss->graphics,
                                                         &boss->animationResource, 0x134, 1, 1, 4);
                Sound_PlaySong(0x2E9);
            }
            if ((++sabata->base.reactionTimer) > 20) {
                Sabata_EnterMovePhase(sabata, 5);
            }
            break;

        case 5: {
            Sabata_SetDirection(sabata, sabata->base.reactionTimer + 15);
            SceneActors_StartEightDirectionAnimation(sabata, &boss->graphics,
                                                     &boss->animationResource, 0x13E, 1, 1, 1);
            Sabata_PlaceSpinEffect(boss->spinEffect, &sabata->base.body.position,
                                     sabata->base.reactionTimer);
            {
                u32 mask = 0x100000;
                sabata->base.actionFlags |= mask;
                sabata->base.actionFlags &= ~0x400000;
            }
            if ((sabata->base.reactionTimer += 16) > 512) {
                Sabata_EnterMovePhase(sabata, 7);
            }
            if (sabata->base.reactionTimer == 128)
                SceneSteeringActor_LaunchBobbingTowardTarget(sabata->base.playerPositions[0], 180, -2);
        } break;

        case 7:
            if (!sabata->base.reactionTimer) {
                Sabata_SetDirection(sabata, 0);
                SceneActors_StartEightDirectionAnimation(sabata, &boss->graphics,
                                                         &boss->animationResource, 0x134, 1, 1, 4);
            }
            if (sabata->base.reactionTimer > 20) {
                Sabata_EnterMovePhase(sabata, 8);
            } else
                sabata->base.reactionTimer++;
            break;

        case 8:
            if (!sabata->base.reactionTimer) {
                Sabata_SetDirection(sabata, 32);
                SceneActors_StartEightDirectionAnimation(sabata, &boss->graphics,
                                                         &boss->animationResource, 0xF4, 1, 1, 1);
                sabata->base.reactionTimer++;
            }
            sabata->base.actionFinished = 1;
            {
                u32 mask = ~4;
                sabata->base.actionFlags &= mask;
            }
            Callback_InvokeActor(sabata, sabata->base.actionTryUpdate);
            break;
    }
}

void SabataMove_Frost(struct Sabata *sabata)
{
    u32 mask;
    if (sabata->base.actionChanged)
        sabata->base.actionChanged = 0;
    switch (sabata->base.reactionPhase) {
        case 0:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics,
                                                         &sabata->animationResource, 0x148, 2, 1, 1);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished) {
                ProximityVolume_SetPosition(sabata->proximityVolume, &sabata->base.body.position);
                Sabata_EnterMovePhase(sabata, 1);
            }
            break;
        case 1:
            if (!sabata->base.reactionTimer)
                SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics,
                                                         &sabata->animationResource, 0x14D, 1, 1, 1);
            mask = 0x200000;
            sabata->base.actionFlags |= 0x200000;
            sabata->base.reactionTimer++;
            mask = 0x50000;
            sabata->base.actionFlags |= 0x50000;
            if (sabata->base.reactionTimer > 120) {
                ProximityVolume_SetPosition(sabata->proximityVolume, &sabata->base.body.position);
                Sabata_EnterMovePhase(sabata, 2);
            }
            break;
        case 2: {
            if (gGameState->sunLevel <= 0) {
                u32 mask = 0x10010;
                sabata->base.actionFlags |= mask;
            } else {
                u32 mask = 0x50000;
                sabata->base.actionFlags |= mask;
            }
            sabata->base.actionFinished = 1;
        } break;
    }
    if (!(u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate)) {
        u32 mask = 0x400000;
        sabata->base.actionFlags |= mask;
    }
}

void SabataMove_Charge(struct Sabata *sabata)
{
    u32 mask;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        Sabata_SetReactionDirection(sabata, 32);
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics,
                                                 &sabata->animationResource, 0xF4, 1, 1, 1);
        Sabata_SetChargePoint(sabata);
        Sabata_EnterMovePhase(sabata, 0);
    }
    mask = 0x400004;
    sabata->base.actionFlags |= mask;
    switch (sabata->base.reactionPhase) {
        case 0:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(sabata, &sabata->graphics,
                                                     &sabata->animationResource, 0x12B, 2, 4);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished == 1) {
                Sabata_EnterMovePhase(sabata, 1);
            }
            break;
        case 1:
            if (!sabata->base.reactionTimer)
                SceneActors_StartUnmirroredAnimation(sabata, &sabata->graphics,
                                                     &sabata->animationResource, 0x12D, 2, 4);
            if (sabata->base.reactionTimer > 30) {
                Sabata_EnterMovePhase(sabata, 2);
            } else
                sabata->base.reactionTimer++;
            break;
        case 2:
            if (!sabata->base.reactionTimer) {
                Sabata_SetPalette(sabata, 4, 5);
                Sound_PlaySong(0x239);
                sabata->base.animationFinished = 1;
                sabata->base.reactionTimer++;
            }
            Sabata_SpawnChargeParticle(sabata, &sabata->chargePoint);
            break;
    }
}

void SabataMove_EndCharge(struct Sabata *sabata)
{
    u32 mask;
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        Sabata_EnterMovePhase(sabata, 0);
        Sound_StopSong(0x239);
    }
    mask = 0x400004;
    sabata->base.actionFlags |= mask;
    switch (sabata->base.reactionPhase) {
        case 0:
            if (++sabata->base.reactionTimer > 8 && !sabata->paletteTimer) {
                Sabata_ResetPalette(sabata);
                Sabata_EnterMovePhase(sabata, 1);
            }
            break;
        case 2:
        default:
            break;
        case 1:
            if (!sabata->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(sabata, &sabata->graphics,
                                                     &sabata->animationResource, 0x12F, 2, 4);
                sabata->base.reactionTimer++;
            }
            if (sabata->base.animationFinished) {
                Sabata_SetDirection(sabata, 32);
                SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics,
                                                         &sabata->animationResource, 0xF4, 1, 1, 4);
                Sabata_EnterMovePhase(sabata, 2);
                sabata->base.actionFinished = 1;
            }
            break;
    }
}

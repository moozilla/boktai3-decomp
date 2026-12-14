#include "bosses/sabata/sabata_reactions.h"

static inline u16 RandomSample(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u16 *)(gRandomIndex * 2 + (u32)gRandomTable);
}

void Sabata_UpdateHitJitter(struct Sabata *eventActor)
{
    u32 flags;
    if (eventActor->base.actionChanged) {
        eventActor->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(eventActor, &eventActor->graphics,
                                              &eventActor->animationResource, 0x114, 1, 1, 4);
        eventActor->jitterTicks = 6;
    }
    if (eventActor->jitterTicks) {
        s32 random = RandomSample();
        eventActor->randomOffset = random >> 8;
        eventActor->jitterTicks--;
        flags = 0x20000;
        eventActor->base.actionFlags |= flags;
    }
    flags = 0x400005;
    eventActor->base.actionFlags |= flags;
    eventActor->base.actionFlags |= 0x40;
    Callback_InvokeActor(eventActor, eventActor->base.actionTryUpdate);
}

static inline s32 ScaleMovement(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

void Sabata_UpdateHitRecoil(struct Sabata *eventActor)
{
    struct Sabata *actor = eventActor;
    u32 one;
    if (eventActor->base.actionChanged) {
        eventActor->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(eventActor, &eventActor->graphics,
                                              &eventActor->animationResource, 0x11a, 1, 1, 4);
        eventActor->base.actionFlags |= 1;
    }
    switch (eventActor->base.reactionPhase) {
        case 0:
            if (eventActor->hitParameter) {
                u32 angle = eventActor->direction;
                eventActor->base.body.motion.x =
                    ScaleMovement(gSineTable[(angle + 64) & 255] * eventActor->hitParameter);
                eventActor->base.body.motion.z = ScaleMovement(gSineTable[angle] * actor->hitParameter);
                actor->hitParameter = (actor->hitParameter * 3) >> 3;
                one = 1;
                eventActor->base.actionFlags |= one;
            } else {
                eventActor->hitParameter = 0;
                SceneActors_StartDirectionalAnimation(eventActor, &eventActor->graphics,
                                                      &eventActor->animationResource, 0x11c, 1, 1,
                                                      1);
                if (eventActor->base.animationFinished)
                    SceneActors_StartDirectionalAnimation(eventActor, &eventActor->graphics,
                                                          &eventActor->animationResource, 0x11e, 1,
                                                          1, 1);
            }
            /* Fall through while the movement animation settles. */
        case 1:
            ++eventActor->base.reactionTimer;
            if (eventActor->base.animationFinished || eventActor->base.reactionTimer > 30) {
                SceneActors_StartEightDirectionAnimation(eventActor, &actor->graphics,
                                                         &actor->animationResource, 0xf4, 1, 1, 1);
                Sabata_EnterSequenceStep(eventActor, 2);
            }
            break;
        case 2:
            eventActor->base.actionFinished = 1;
            break;
    }
}

void Sabata_UpdateRemovalSequence(struct Sabata *actor)
{
    u32 mask;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Sabata_EnterSequenceStep(actor, 0);
        SceneActors_StartEightDirectionAnimation(actor, &actor->graphics, &actor->animationResource,
                                                 0x114, 2, 1, 4);
        Sound_PlaySong(0x2EB);
        SceneSteeringActor_RequestRemovalAll();
    }
    switch (actor->base.reactionPhase) {
        case 0:
            if (++actor->base.reactionTimer > 15 && !Player_IsSlotInActionTwelveOrThirtyEight(0)) {
                SceneActors_RunFirstEventScript(actor, &actor->graphics.position);
                Sabata_EnterSequenceStep(actor, 1);
            }
            break;
        case 1:
            if (!actor->base.reactionTimer) {
                SceneActors_StartEightDirectionAnimation(actor, &actor->graphics,
                                                         &actor->animationResource, 0x148, 2, 1, 4);
                Anim_SetFrameDurationScale(&actor->graphics, 0x100);
                actor->base.reactionTimer++;
            }
            if (actor->base.animationFinished) {
                Sabata_EnterSequenceStep(actor, 2);
            }
            break;
        case 2:
            if (actor->graphics.status & 2) {
                Sabata_EnterSequenceStep(actor, 3);
                SceneActors_RunSecondEventScript(actor, &actor->graphics.position);
            }
            break;
    }
    mask = 0xD;
    actor->base.actionFlags |= mask;
}

static inline void Sabata_SetReactionDirection(struct Sabata *eventActor, int angle)
{
    eventActor->base.body.direction = angle;
    {
        s32 d = (eventActor->base.body.direction + 0x60) >> 6;
        u32 mask = 3;
        mask &= d;
        eventActor->base.animationFacing4 = mask;
    }
    {
        s32 d = (eventActor->base.body.direction + 0x70) >> 5;
        u32 mask = 7;
        mask &= d;
        eventActor->base.animationFacing8 = mask;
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

static inline void Sabata_SetPalette(struct Sabata *eventActor, u32 mode, u32 shift)
{
    eventActor->paletteMode = mode;
    eventActor->paletteShift = shift;
    eventActor->paletteTimer = 0;
    eventActor->graphics.palette = eventActor->paletteData;
}

static inline void AddPosition(struct ContactPosition *out, struct SceneActorBody *a,
                               struct ContactPosition *b)
{
    out->x = b->x + a->position.x;
    out->y = a->position.y + b->y;
    out->z = b->z + a->position.z;
}

static inline void SetHorizontalVelocity(struct Sabata *eventActor, u32 angle, s32 speed)
{
    eventActor->base.body.motion.x = ScaleCoordinate(gSineTable[(angle + 64) & 255] * speed);
    eventActor->base.body.motion.z = ScaleCoordinate(gSineTable[angle & 255] * speed);
}

static inline void FinishLunge(struct Sabata *eventActor, void *callback, u8 phase)
{
    Sabata_SetControl(eventActor, callback, phase);
    eventActor->base.actionFinished = 1;
}

static inline int HeightInvalid(u32 difference, u32 limit)
{
    return difference > limit;
}

void Sabata_UpdateLungeApproach(struct Sabata *eventActor)
{
    bool32 reached = FALSE;
    struct Sabata *actor = eventActor;
    int dx, dz, angle;
    int speed;
    u32 mask;
    int radiusSquared;
    if (eventActor->base.actionChanged) {
        eventActor->base.actionChanged = 0;
        ProximityVolume_TranslateBounds(eventActor->bounds, &eventActor->base.body.position);
        actor->targetReached = 0;
        if (actor->attackFlags & 2)
            Sound_PlaySong(0x540);
        actor->attackFlags &= ~2;
    }
    if (actor->movementMode == 1)
        Sabata_TestPlayerInAttackArea(actor);
    else if (actor->movementMode == 3)
        SabataPosition_TestPath(actor, &actor->movementTarget);
    mask = 0x480004;
    eventActor->base.actionFlags |= mask;
    if (eventActor->base.reactionTimer == 8)
        Sound_PlaySong(0x344);
    if (++eventActor->base.reactionTimer > 15) {
        u32 mask = ~0x50010;
        eventActor->base.actionFlags &= mask;
        FinishLunge(eventActor, ActorAnimation_UpdateDirectional, 1);
        return;
    }
    if ((eventActor->base.reactionTimer - 5) <= 7) {
        u32 mask = 0x10010;
        eventActor->base.actionFlags |= mask;
    } else {
        u32 mask = 0x50000;
        eventActor->base.actionFlags |= mask;
    }
    if (eventActor->base.reactionTimer > 7)
        Sabata_SetPalette(actor, 1, 5);
    radiusSquared = 2500;
    speed = 32;
    dx = actor->destination.x - eventActor->base.body.position.x;
    dz = actor->destination.z - eventActor->base.body.position.z;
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
        eventActor->base.body.motion.x = dx;
        eventActor->base.body.motion.z = dz;
        actor->targetReached = TRUE;
        SceneActors_StartEightDirectionAnimation(eventActor, &actor->graphics,
                                                 &actor->animationResource, 0xF4, 1, 1, 4);
    } else {
        SetHorizontalVelocity(eventActor, angle, speed);
        Sabata_SetReactionDirection(eventActor, angle);
        SceneActors_StartEightDirectionAnimation(eventActor, &actor->graphics,
                                                 &actor->animationResource, 0xF9, 1, 1, 4);
    }
}

void Sabata_UpdateTimedAnimation(struct Sabata *actor, s32 tick)
{
    u32 mask;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Sabata_SetReactionDirection(actor, actor->base.playerBearings[0]);
        mask = 0x400004;
        actor->base.actionFlags |= mask;
    }
    SceneActors_StartEightDirectionAnimation(actor, &actor->graphics, &actor->animationResource,
                                             0xF4, 1, 1, 4);
    if (tick == 1) {
        if (actor->base.actionPhase == 6)
            ActorAttachment_PlayEffect(actor, 3);
        else
            ActorAttachment_PlayEffect(actor, 1);
    }
    if (tick > 30)
        actor->base.actionFinished = 1;
    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate)) {
        u32 mask = 0x40;
        actor->base.actionFlags |= mask;
    }
}

void Sabata_UpdateTimedResponse(struct Sabata *actor, s32 tick)
{
    u32 mask;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        ActorAttachment_PlayEffect(actor, 2);
        SceneActors_StartEightDirectionAnimation(actor, &actor->graphics, &actor->animationResource,
                                                 0xF4, 1, 1, 4);
        mask = 0x400004;
        actor->base.actionFlags |= mask;
    }
    if (tick > 30)
        actor->base.actionFinished = 1;
    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate)) {
        u32 mask = 0x40;
        actor->base.actionFlags |= mask;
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

static inline void Sabata_SetDirection(struct Sabata *eventActor, u32 heading)
{
    eventActor->base.body.direction = heading;
    eventActor->base.animationFacing4 = FourWay(eventActor->base.body.direction);
    eventActor->base.animationFacing8 = EightWay(eventActor->base.body.direction);
}

void Sabata_UpdateSummonSpinSequence(struct Sabata *eventActor)
{
    struct Sabata *boss = eventActor;
    u32 mask;
    u8 paletteShift;
    if (eventActor->base.actionChanged) {
        eventActor->base.actionChanged = 0;
        boss->impactCount = 0;
        Sabata_EnterSequenceStep(eventActor, 0);
    }
    mask = 0x400004;
    eventActor->base.actionFlags |= mask;
    switch (eventActor->base.reactionPhase) {
        case 0: {
            u32 zero = eventActor->base.reactionTimer;
            if (!zero) {
                Sabata_SetDirection(eventActor, 32);
                SceneActors_StartEightDirectionAnimation(eventActor, &boss->graphics,
                                                         &boss->animationResource, 0xF4, 1, 1, 4);
                Sound_PlaySong(0x2E4);
                Sound_PlaySong(0x1A8);
                paletteShift = 5;
                boss->paletteMode = 3;
                boss->paletteShift = paletteShift;
                boss->paletteTimer = zero;
                boss->graphics.palette = boss->paletteData;
            }
            if ((++eventActor->base.reactionTimer) > 8) {
                Sabata_EnterSequenceStep(eventActor, 1);
            }
            break;
        }

        case 1:
            if (!eventActor->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(eventActor, &boss->graphics,
                                                     &boss->animationResource, 0x12B, 2, 4);
                eventActor->base.reactionTimer++;
            }
            if (eventActor->base.animationFinished == 1) {
                Sabata_EnterSequenceStep(eventActor, 2);
            }
            break;

        case 2:
            if (!eventActor->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(eventActor, &boss->graphics,
                                                     &boss->animationResource, 0x12D, 2, 4);
                Sabata_SpawnBobbingFormation(eventActor);
            }
            if (eventActor->base.reactionTimer > 30) {
                Sabata_EnterSequenceStep(eventActor, 3);
            } else
                eventActor->base.reactionTimer++;
            break;

        case 3:
            if (!eventActor->base.reactionTimer)
                SceneActors_StartUnmirroredAnimation(eventActor, &boss->graphics,
                                                     &boss->animationResource, 0x12F, 2, 4);
            if ((++eventActor->base.reactionTimer) > 30) {
                Sabata_EnterSequenceStep(eventActor, 4);
            }
            break;

        case 4:
            if (!eventActor->base.reactionTimer) {
                Sabata_SetDirection(eventActor, 0);
                SceneActors_StartEightDirectionAnimation(eventActor, &boss->graphics,
                                                         &boss->animationResource, 0x134, 1, 1, 4);
                Sound_PlaySong(0x2E9);
            }
            if ((++eventActor->base.reactionTimer) > 20) {
                Sabata_EnterSequenceStep(eventActor, 5);
            }
            break;

        case 5: {
            Sabata_SetDirection(eventActor, eventActor->base.reactionTimer + 15);
            SceneActors_StartEightDirectionAnimation(eventActor, &boss->graphics,
                                                     &boss->animationResource, 0x13E, 1, 1, 1);
            ActorEffect_SpawnAtAngle(boss->effect, &eventActor->base.body.position,
                                     eventActor->base.reactionTimer);
            {
                u32 mask = 0x100000;
                eventActor->base.actionFlags |= mask;
                eventActor->base.actionFlags &= ~0x400000;
            }
            if ((eventActor->base.reactionTimer += 16) > 512) {
                Sabata_EnterSequenceStep(eventActor, 7);
            }
            if (eventActor->base.reactionTimer == 128)
                SceneSteeringActor_LaunchBobbingTowardTarget(eventActor->base.playerPositions[0], 180, -2);
        } break;

        case 7:
            if (!eventActor->base.reactionTimer) {
                Sabata_SetDirection(eventActor, 0);
                SceneActors_StartEightDirectionAnimation(eventActor, &boss->graphics,
                                                         &boss->animationResource, 0x134, 1, 1, 4);
            }
            if (eventActor->base.reactionTimer > 20) {
                Sabata_EnterSequenceStep(eventActor, 8);
            } else
                eventActor->base.reactionTimer++;
            break;

        case 8:
            if (!eventActor->base.reactionTimer) {
                Sabata_SetDirection(eventActor, 32);
                SceneActors_StartEightDirectionAnimation(eventActor, &boss->graphics,
                                                         &boss->animationResource, 0xF4, 1, 1, 1);
                eventActor->base.reactionTimer++;
            }
            eventActor->base.actionFinished = 1;
            {
                u32 mask = ~4;
                eventActor->base.actionFlags &= mask;
            }
            Callback_InvokeActor(eventActor, eventActor->base.actionTryUpdate);
            break;
    }
}

void Sabata_UpdateDelayedFinish(struct Sabata *actor)
{
    u32 mask;
    if (actor->base.actionChanged)
        actor->base.actionChanged = 0;
    switch (actor->base.reactionPhase) {
        case 0:
            if (!actor->base.reactionTimer) {
                SceneActors_StartEightDirectionAnimation(actor, &actor->graphics,
                                                         &actor->animationResource, 0x148, 2, 1, 1);
                actor->base.reactionTimer++;
            }
            if (actor->base.animationFinished) {
                ProximityVolume_SetPosition(actor->proximityVolume, &actor->base.body.position);
                Sabata_EnterSequenceStep(actor, 1);
            }
            break;
        case 1:
            if (!actor->base.reactionTimer)
                SceneActors_StartEightDirectionAnimation(actor, &actor->graphics,
                                                         &actor->animationResource, 0x14D, 1, 1, 1);
            mask = 0x200000;
            actor->base.actionFlags |= 0x200000;
            actor->base.reactionTimer++;
            mask = 0x50000;
            actor->base.actionFlags |= 0x50000;
            if (actor->base.reactionTimer > 120) {
                ProximityVolume_SetPosition(actor->proximityVolume, &actor->base.body.position);
                Sabata_EnterSequenceStep(actor, 2);
            }
            break;
        case 2: {
            if (gGameState->sunLevel <= 0) {
                u32 mask = 0x10010;
                actor->base.actionFlags |= mask;
            } else {
                u32 mask = 0x50000;
                actor->base.actionFlags |= mask;
            }
            actor->base.actionFinished = 1;
        } break;
    }
    if (!(u8)Callback_InvokeActor(actor, actor->base.actionTryUpdate)) {
        u32 mask = 0x400000;
        actor->base.actionFlags |= mask;
    }
}

void Sabata_UpdateChargePaletteSequence(struct Sabata *eventActor)
{
    u32 mask;
    if (eventActor->base.actionChanged) {
        eventActor->base.actionChanged = 0;
        Sabata_SetReactionDirection(eventActor, 32);
        SceneActors_StartEightDirectionAnimation(eventActor, &eventActor->graphics,
                                                 &eventActor->animationResource, 0xF4, 1, 1, 1);
        SabataPosition_SetOffsetPoint(eventActor);
        Sabata_EnterSequenceStep(eventActor, 0);
    }
    mask = 0x400004;
    eventActor->base.actionFlags |= mask;
    switch (eventActor->base.reactionPhase) {
        case 0:
            if (!eventActor->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(eventActor, &eventActor->graphics,
                                                     &eventActor->animationResource, 0x12B, 2, 4);
                eventActor->base.reactionTimer++;
            }
            if (eventActor->base.animationFinished == 1) {
                Sabata_EnterSequenceStep(eventActor, 1);
            }
            break;
        case 1:
            if (!eventActor->base.reactionTimer)
                SceneActors_StartUnmirroredAnimation(eventActor, &eventActor->graphics,
                                                     &eventActor->animationResource, 0x12D, 2, 4);
            if (eventActor->base.reactionTimer > 30) {
                Sabata_EnterSequenceStep(eventActor, 2);
            } else
                eventActor->base.reactionTimer++;
            break;
        case 2:
            if (!eventActor->base.reactionTimer) {
                Sabata_SetPalette(eventActor, 4, 5);
                Sound_PlaySong(0x239);
                eventActor->base.animationFinished = 1;
                eventActor->base.reactionTimer++;
            }
            SceneActors_SpawnConvergingParticle(eventActor, &eventActor->offsetPoint);
            break;
    }
}

void Sabata_UpdateSongStopTransition(struct Sabata *actor)
{
    u32 mask;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Sabata_EnterSequenceStep(actor, 0);
        Sound_StopSong(0x239);
    }
    mask = 0x400004;
    actor->base.actionFlags |= mask;
    switch (actor->base.reactionPhase) {
        case 0:
            if (++actor->base.reactionTimer > 8 && !actor->paletteTimer) {
                Sabata_ResetAttackSequence(actor);
                Sabata_EnterSequenceStep(actor, 1);
            }
            break;
        case 2:
        default:
            break;
        case 1:
            if (!actor->base.reactionTimer) {
                SceneActors_StartUnmirroredAnimation(actor, &actor->graphics,
                                                     &actor->animationResource, 0x12F, 2, 4);
                actor->base.reactionTimer++;
            }
            if (actor->base.animationFinished) {
                Sabata_SetDirection(actor, 32);
                SceneActors_StartEightDirectionAnimation(actor, &actor->graphics,
                                                         &actor->animationResource, 0xF4, 1, 1, 4);
                Sabata_EnterSequenceStep(actor, 2);
                actor->base.actionFinished = 1;
            }
            break;
    }
}

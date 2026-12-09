#include "effects/scene/scene_effect.h"

/* Tentative family: an animated actor with an embedded scaled shadow. */

void ScaledShadow_Enable(void *);

static inline void ChangeState(struct SceneEffectActor *actor, u32 state)
{
    actor->state = state;
    actor->entered = 0;
    actor->phase = 0;
}

void ShadowActor_UpdateTransition(struct SceneEffectActor *actor)
{
    if (!actor->entered) {
        Anim_SetKeyframes(&actor->animation, actor->animationData, 5, 2, 0);
        actor->entered++;
    } else if (actor->animationEnded) {
        Anim_SetKeyframes(&actor->animation, actor->animationData, 0, 2, 0);
        ScaledShadow_Enable(actor->shadow);
        switch (actor->state) {
            case 3:
                ChangeState(actor, 4);
                break;
            case 6:
                ChangeState(actor, 7);
                break;
            case 0:
            default:
                ChangeState(actor, 1);
                break;
        }
    }
}

void ScaledShadow_Disable(void *);

void SceneEffect_UpdateFinishAnimation(struct SceneEffectActor *actor)
{
    if (!actor->entered) {
        Anim_SetKeyframes(&actor->animation, actor->animationData, 6, 2, 0);
        ScaledShadow_Disable(actor->shadow);
        actor->entered++;
    } else if (actor->animationEnded) {
        actor->update = 0;
        if (actor->destroy) {
            Callback_InvokeActor(actor, actor->destroy);
            actor->destroy = 0;
        }
    }
}

void SceneActor_SetSavedPositionOffset(struct SceneEffectActor *actor)
{
    ShadowActor_UpdateTransition(actor);
    if (actor->animation.flags & 4) {
        actor->animation.position.x = gGameState->positionX + 0x120;
        actor->animation.position.y = gGameState->positionY;
        actor->animation.position.z = gGameState->positionZ - 0x120;
    } else {
        actor->animation.position.x = gGameState->positionX - 0x120;
        actor->animation.position.y = gGameState->positionY;
        actor->animation.position.z = gGameState->positionZ + 0x120;
    }
}

/* Same tentative actor layout as ShadowActor_UpdateTransition. */

static const struct ContactPosition sShadowActorActionVectors[] = {
    {64, 192, -64}, {192, 192, -192}, {320, 192, -320}};

static const struct ContactPosition sShadowActorMirroredActionVectors[] = {
    {-64, 192, 64}, {-192, 192, 192}, {-320, 192, 320}};

static inline void SetRegionFlag(struct ContactCollider *region, u32 bit)
{
    region->flags = bit | (u16)region->flags;
}

void ShadowActor_UpdateThreeStageAction(struct SceneEffectActor *actor)
{
    struct ContactCollider *region;
    const struct ContactPosition *vector;
    u8 *counter;
    switch (actor->entered) {
        case 1:
        case 2:
            region = &actor->collider;
            goto configure;
        case 0:
            Anim_SetKeyframes(&actor->animation, actor->animationData, 1, 2, 0);
            region = &actor->collider;
            {
                s32 mask = ~4;
                region->flags &= mask;
            }
        configure:
            if (actor->animation.flags & 4)
                vector = &sShadowActorMirroredActionVectors[actor->entered];
            else
                vector = &sShadowActorActionVectors[actor->entered];
            region->offset = *vector;
            counter = &actor->entered;
            break;
        default: {
            struct ContactCollider *region2 = &actor->collider;
            SetRegionFlag(region2, 4);
            if (!actor->animationEnded)
                return;
            if (actor->phase > 4) {
                ChangeState(actor, 2);
                return;
            }
            actor->entered = 0;
            counter = &actor->phase;
        } break;
    }
    (*counter)++;
}

s32 __divsi3(s32, s32);

static inline s32 ShiftTowardZero(s32 value, s32 shift)
{
    s32 result;
    if (value >= 0)
        result = value >> shift;
    else
        result = -((-value) >> shift);
    return result;
}

static inline void ProjectPosition(struct ContactPosition *out, struct ContactPosition *in)
{
    s32 a, b, c, d, x = in->x, z = in->z;
    out->x = ShiftTowardZero(3 * (x - z), 5);
    a = ShiftTowardZero(3 * (x + z), 5);
    b = ShiftTowardZero(3 * in->y, 5);
    c = a - b;
    d = a + b;
    out->x = out->x - (*(struct ContactPosition *)gCameraOrigin).x + 120;
    out->y = c - (*(struct ContactPosition *)gCameraOrigin).y + 80;
    out->z = d - (*(struct ContactPosition *)gCameraOrigin).z;
}

static inline void UnprojectPosition(struct ContactPosition *out, struct ContactPosition *in, s32 y)
{
    s32 a, b, c;
    a = in->x + (*(struct ContactPosition *)gCameraOrigin).x - 120;
    b = in->y + (*(struct ContactPosition *)gCameraOrigin).y - 80;
    c = __divsi3((a + b) << 5, 3) + y;
    out->x = ShiftTowardZero(c, 1);
    out->y = y;
    c = __divsi3((b - a) << 5, 3) + y;
    out->z = ShiftTowardZero(c, 1);
}

void SceneEffect_SetScreenEdgePosition(struct SceneEffectActor *actor)
{
    struct ContactPosition position;
    struct ContactPosition screen;
    ShadowActor_UpdateTransition(actor);
    position.x = gGameState->positionX;
    position.y = gGameState->positionY;
    position.z = gGameState->positionZ;
    ProjectPosition(&screen, &position);
    if (actor->animation.flags & 4)
        screen.x = 0xe0;
    else
        screen.x = 0x10;
    UnprojectPosition(&position, &screen, gGameState->positionY);
    actor->animation.position.x = position.x;
    actor->animation.position.y = position.y;
    actor->animation.position.z = position.z;
}

void SceneEffect_UpdateRingSpawn(struct SceneEffectActor *actor)
{
    if (!actor->entered) {
        Anim_SetKeyframes(&actor->animation, actor->animationData, 3, 2, 0);
        if (actor->animation.flags & 4) {
            struct ContactPosition screen, world;
            s32 y;
            ProjectPosition(&screen, &actor->animation.position);
            y = actor->animation.position.y + 213;
            screen.x -= 39;
            screen.y -= 20;
            UnprojectPosition(&world, &screen, y);
            SceneEntryPool_CreateEntry(actor->owner, &world, 1);
        } else {
            struct ContactPosition screen, world;
            s32 y;
            ProjectPosition(&screen, &actor->animation.position);
            y = actor->animation.position.y + 213;
            screen.x += 39;
            screen.y -= 20;
            UnprojectPosition(&world, &screen, y);
            SceneEntryPool_CreateEntry(actor->owner, &world, 0);
        }
        actor->entered++;
    } else if (actor->animationEnded) {
        ChangeState(actor, 5);
    }
}

// Tentative: enters from the screen edge before resuming its world-space animation.

void SceneEffect_UpdateArrival(struct SceneEffectActor *actor)
{
    struct SceneEffectPackedPosition input;
    struct ContactPosition screen;
    struct ContactPosition world;
    if (!actor->entered) {
        Anim_SetKeyframes(&actor->animation, actor->animationData, 5, 1, 0);
        actor->animation.flags |= 0x10;
        input.x = gGameState->positionX;
        input.y = gGameState->positionY;
        input.z = gGameState->positionZ;
        ProjectPosition(&screen, (struct ContactPosition *)&input);
        if (actor->animation.flags & 4)
            screen.x = 264;
        else
            screen.x = -24;
        actor->animation.position.x = screen.x;
        actor->animation.position.y = screen.y;
        actor->entered++;
    } else {
        if (actor->animation.flags & 4) {
            actor->animation.position.x -= 7;
            if (actor->animation.position.x > 184)
                return;
            actor->animation.position.x = 184;
        } else {
            actor->animation.position.x += 7;
            if (actor->animation.position.x < 56)
                return;
            actor->animation.position.x = 56;
        }
        actor->animation.flags &= ~0x10;
        UnprojectPosition(&world, &actor->animation.position, gGameState->positionY);
        actor->animation.position.x = world.x;
        actor->animation.position.y = world.y;
        actor->animation.position.z = world.z;
        Anim_SetKeyframes(&actor->animation, actor->animationData, 0, 2, 0);
        ScaledShadow_Enable(actor->shadow);
        ChangeState(actor, 7);
    }
}

static const struct ContactPosition sSceneEffectRecoilOffset1 = {64, 128, -64};
static const struct ContactPosition sSceneEffectRecoilOffset2 = {192, 128, -192};
static const struct ContactPosition sSceneEffectRecoilOffset3 = {320, 128, -320};
static const struct ContactPosition sSceneEffectRecoilOffset4 = {448, 128, -448};
static const struct ContactPosition sSceneEffectRecoilOffset1Mirrored = {-64, 128, 64};
static const struct ContactPosition sSceneEffectRecoilOffset2Mirrored = {-192, 128, 192};
static const struct ContactPosition sSceneEffectRecoilOffset3Mirrored = {-320, 128, 320};
static const struct ContactPosition sSceneEffectRecoilOffset4Mirrored = {-448, 128, 448};

static inline u8 *SceneEffect_GetRecoilTimer(struct SceneEffectActor *actor)
{
    return &actor->phase;
}

void SceneEffect_UpdateRecoil(struct SceneEffectActor *actor)
{
    u16 nextState;
    switch (actor->entered) {
        case 0:
            Anim_SetKeyframes(&actor->animation, actor->animationData, 4, 2, 0);
            actor->entered++;
            break;

        case 1:
            if (actor->phase <= 7)
                actor->phase++;
            else {
                {
                    u8 nextPhase = 2;
                    actor->entered = nextPhase;
                }
                actor->phase = 0;
                if (actor->animation.flags & 4) {
                    actor->velocity.x = -48;
                    actor->velocity.y = 0;
                    actor->velocity.z = 48;
                } else {
                    actor->velocity.x = 48;
                    actor->velocity.y = 0;
                    actor->velocity.z = -48;
                }
            }
            break;

        case 2:
            actor->animation.position.x += actor->velocity.x;
            actor->animation.position.z += actor->velocity.z;
            if (actor->animation.flags & 4) {
                actor->velocity.x += 2;
                actor->velocity.z -= 2;
                if (actor->velocity.x > 0) {
                    actor->velocity.x = 0;
                    actor->velocity.z = 0;
                }
            } else {
                actor->velocity.x -= 2;
                actor->velocity.z += 2;
                if (actor->velocity.x < 0) {
                    actor->velocity.x = 0;
                    actor->velocity.z = 0;
                }
            }
            if (actor->animationEnded) {
                actor->entered++;
                actor->phase = 0;
            }
            break;

        default: {
            u8 *timer = SceneEffect_GetRecoilTimer(actor);
            if (*timer <= 3) {
                (*timer)++;
            } else {
                nextState = 8;
                actor->state = nextState;
                actor->entered = 0;
                actor->phase = 0;
            }
            break;
        }
    }

    switch (actor->animation.frame) {
        case 5:
        case 6: {
            struct ContactCollider *collider = &actor->collider;
            u32 mask = 4;
            collider->flags = ~mask & collider->flags;
            if (actor->animation.flags & mask)
                collider->offset = sSceneEffectRecoilOffset1Mirrored;
            else
                collider->offset = sSceneEffectRecoilOffset1;
            break;
        }
        case 7: {
            if (actor->animation.flags & 4) {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset2Mirrored;
            } else {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset2;
            }
            break;
        }
        case 15: {
            if (actor->animation.flags & 4) {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset3Mirrored;
            } else {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset3;
            }
            break;
        }
        case 16: {
            if (actor->animation.flags & 4) {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset4Mirrored;
            } else {
                struct ContactCollider *collider = &actor->collider;
                collider->offset = sSceneEffectRecoilOffset4;
            }
            break;
        }
        default: {
            struct ContactCollider *collider = &actor->collider;
            collider->flags |= 4;
            break;
        }
    }
}

static void (*const sSceneEffectStateCallbacks[])(struct SceneEffectActor *) = {
    SceneActor_SetSavedPositionOffset, ShadowActor_UpdateThreeStageAction,
    SceneEffect_UpdateFinishAnimation, SceneEffect_SetScreenEdgePosition,
    SceneEffect_UpdateRingSpawn,       SceneEffect_UpdateFinishAnimation,
    SceneEffect_UpdateArrival,         SceneEffect_UpdateRecoil,
    SceneEffect_UpdateFinishAnimation,
};

void SceneEffect_UpdateActor(void *arg)
{
    struct SceneEffectActor *actor = arg;
    Callback_InvokeActor(actor, sSceneEffectStateCallbacks[actor->state]);
    Collider_Refresh(&actor->collider);
    Collider_SetPosition(&actor->collider, &actor->animation.position, 0);
}

void ScaledShadow_Destroy(void *);

void SceneEffect_DestroyActor(void *arg)
{
    struct SceneEffectActor *actor = arg;
    ScaledShadow_Destroy(actor->shadow);
    Collider_Remove(&actor->collider);
    if (actor->animation.registered) {
        Anim_Remove(&actor->animation);
    }
}

static const struct ContactPosition sSceneEffectZeroVector = {0};
static const struct ContactPosition sSceneEffectNormalColliderBounds = {64, 32, 64};
static const struct ContactPosition sSceneEffectSpecialColliderBounds = {64, 128, 64};

s32 ResourceHeader_Relocate(void *, void *);

void AnimSprite_InitLinked(void *, void *, int, int, int, int, int, const void *);

void ScaledShadow_InitializeDefault(void *, void *);

void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);

void SceneEffect_InitActor(struct SceneEffectActor *actor, s32 mode, s32 flip)
{
    void *resource = ScriptProc_Start(0xCB05, 0x658);
    struct ContactCollider *specialCollider;
    struct ContactCollider *normalCollider;
    void (*update)(void *);
    void (*destroy)(void *);
    ResourceHeader_Relocate(actor->animationData, resource);
    AnimSprite_InitLinked(&actor->animation, actor->animationData, 0, 0, 2, 0, 0x3c,
                          &sSceneEffectZeroVector);
    Anim_SetKeyframes(&actor->animation, actor->animationData, 5, 1, 0);
    if (flip)
        actor->animation.flags |= 4;
    else
        actor->animation.flags &= ~4;
    ScaledShadow_InitializeDefault(actor->shadow, &actor->animation.position);
    ScaledShadow_Disable(actor->shadow);
    switch (mode) {
        case 0:
            ChangeState(actor, mode);
            normalCollider = &actor->collider;
            Collider_Init(normalCollider, 0, 0x2105, 0, 0x10, &sSceneEffectZeroVector,
                          &sSceneEffectZeroVector);
            Collider_SetAttackProperties(normalCollider, actor->owner->actorPower,
                                         actor->owner->actorElement, 0x10, mode, mode);
            normalCollider->bounds = sSceneEffectNormalColliderBounds;
            break;
        case 1:
            ChangeState(actor, 3);
            Collider_Init(&actor->collider, 0, 0x2105, 0, 0x10, &sSceneEffectZeroVector,
                          &sSceneEffectZeroVector);
            break;
        case 2:
        case 3:
            ChangeState(actor, 6);
            specialCollider = &actor->collider;
            Collider_Init(specialCollider, 0, 0x2105, 0, 0x10, &sSceneEffectZeroVector,
                          &sSceneEffectZeroVector);
            Collider_SetAttackProperties(specialCollider, actor->owner->specialPower,
                                         actor->owner->specialElement, 1, 0x40000, 0);
            specialCollider->bounds = sSceneEffectSpecialColliderBounds;
            break;
    }
    if (flip) {
        u8 facing = 0x60;
        actor->collider.direction = facing;
    } else {
        u8 facing = 0xe0;
        actor->collider.direction = facing;
    }
    update = SceneEffect_UpdateActor;
    destroy = SceneEffect_DestroyActor;
    actor->update = update;
    actor->destroy = destroy;
}

struct SceneEffectQueue;

/* Tentative: claims the pool's single actor slot and initializes its mode. */

struct SceneEffectActor *SceneEffect_AllocateActor(struct SceneEffectQueue *pool, s32 mode,
                                                   s32 flag)
{
    struct SceneEffectActor *actor = NULL;
    s32 i;

    for (i = 0; i < 1; i++) {
        if (!((pool->actorsUsed >> i) & 1)) {
            actor = &pool->actors[i];
            pool->actorsUsed |= 1 << i;
            break;
        }
    }
    if (!actor)
        return NULL;
    actor->owner = pool;
    SceneEffect_InitActor(actor, mode, flag);
    return actor;
}

u32 SceneEffect_LoadRingAnimation(void)
{
    return ScriptProc_Start(0x922E, 0x6946);
}

void Anim_RestartSequence(void *, u32, u32, u32, u32);

static inline s32 RingProjectionScale(s32 v)
{
    s32 r;
    if (v >= 0)
        r = v >> 5;
    else
        r = -((-v) >> 5);
    return r;
}

void SceneEffectRing_Update(void *param)
{
    struct SceneEffectRing *ring = param;
    s16 screen[3];
    s16 *out = screen;
    s16 *position = &ring->sprite.position.x;
    s32 x = position[0], z = position[2], a, c, y;
    u8 *mode;
    struct ContactPosition *worldPosition;
    u32 zero;
    out[0] = RingProjectionScale(3 * (x - z));
    c = RingProjectionScale(3 * (x + z));
    y = RingProjectionScale(3 * position[1]);
    a = c - y;
    zero = 0;
    c = c + y;
    out[0] = out[0] - gCameraOrigin[0] + 120;
    out[1] = a - gCameraOrigin[1] + 80;
    c = c - gCameraOrigin[2];
    out[2] = c;
    if ((u16)(screen[0] + 0x20) > 0x130) {
        ring->update = zero;
        if (ring->destroy) {
            Callback_InvokeActor(ring, ring->destroy);
            ring->destroy = zero;
        }
        return;
    }
    mode = &ring->mode;
    switch (*mode) {
        default:
            worldPosition = &ring->sprite.position;
            break;
        case 0:
            if (ring->animationEnded != 0) {
                Anim_RestartSequence(&ring->sequence, SceneEffect_LoadRingAnimation(), 1, 0, zero);
                (*mode)++;
            }
        case 1:
            ring->sprite.position.x += 0x50;
            ring->sprite.position.z -= 0x50;
            worldPosition = &ring->sprite.position;
            break;
        case 0x10:
            if (ring->animationEnded != 0) {
                Anim_RestartSequence(&ring->sequence, SceneEffect_LoadRingAnimation(), 1, 0, zero);
                (*mode)++;
            }
        case 0x11:
            ring->sprite.position.x -= 0x50;
            ring->sprite.position.z += 0x50;
            worldPosition = &ring->sprite.position;
            break;
    }
    Collider_Refresh(&ring->collider);
    Collider_SetPosition(&ring->collider, worldPosition, 0);
}

void SceneEffect_DestroyRing(void *arg)
{
    struct SceneEffectRing *ring = arg;
    Collider_Remove(&ring->collider);
    Sprite_Remove(&ring->sprite);
}

static const struct ContactPosition sSceneEffectRingColliderOffset = {0};
static const struct ContactPosition sSceneEffectRingColliderBounds = {32, 32, 32};

void SceneEffect_InitializeRing(struct SceneEffectQueue *owner, struct SceneEffectRing *ring,
                                struct ContactPosition *pos, u32 mode)
{
    u32 animation = SceneEffect_LoadRingAnimation();
    void *data = ring->animation;
    struct ContactCollider *collider;
    void (*update)(void *);
    void (*destroy)(void *);
    AnimData_Load(data, 0x856e);
    AnimData_SelectPaletteBank(data, 0x101);
    Sprite_Init(&ring->sprite, data, 0);
    Anim_RestartSequence(&ring->sequence, animation, 0, 0, 0);
    ring->sprite.position = *pos;
    ring->animationEnded = 0;
    collider = &ring->collider;
    Collider_Init(collider, 0, 0x2101, 0, 0x10, &sSceneEffectRingColliderOffset,
                  &sSceneEffectRingColliderOffset);
    Collider_SetAttackProperties(collider, owner->ringPower, owner->ringElement, 0x10, 0x80000, 0);
    collider->offset = sSceneEffectRingColliderOffset;
    collider->bounds = sSceneEffectRingColliderBounds;
    if (mode) {
        ring->mode = 0x10;
        {
            u8 facing = 0x60;
            collider->direction = facing;
        }
    } else {
        ring->mode = 0;
        {
            u8 facing = 0xe0;
            collider->direction = facing;
        }
    }
    update = SceneEffectRing_Update;
    destroy = SceneEffect_DestroyRing;
    ring->update = update;
    ring->destroy = destroy;
}

void SceneEntryPool_CreateEntry(struct SceneEffectQueue *pool, struct ContactPosition *position,
                                u32 mode)
{
    struct SceneEffectRing *entry = 0;
    s32 index;
    for (index = 0; index < 4; index++) {
        if (!((pool->ringsUsed >> index) & 1)) {
            entry = &pool->rings[index];
            pool->ringsUsed |= 1 << index;
            break;
        }
    }
    if (entry)
        SceneEffect_InitializeRing(pool, entry, position, mode);
}

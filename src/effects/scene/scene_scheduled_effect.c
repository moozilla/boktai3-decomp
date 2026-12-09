#include "effects/scene/scene_scheduled_effect.h"
#include "global.h"
#include "engine/ram.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/collision/contact_actor.h"
#include "engine/engine_pause.h"
#include "player/player_slot_status.h"
#include "scene/collision/contact_position.h"

u8 SpriteEffectSet_UpdateAnimState(struct SceneScheduledEffect *);

void Collider_SetPosition(void *, void *, u32);

s32 Collider_Refresh(void *);

void SceneScheduledEffect_UpdateEntry(struct SceneScheduledEffect *s)
{
    if (SpriteEffectSet_UpdateAnimState(s) == 0) {
        if ((s16)s->variant == 1) {
            struct ContactCollider *p = &s->collider;
            Collider_SetPosition(p, &s->position, 0);
            Collider_Refresh(p);
        }
        s->timer++;
    }
}

/* SceneScheduledEffect_FinalizeEntry: Empty hook beside the entry updater; entry finalization role is tentative */

void SceneScheduledEffect_FinalizeEntry(void)
{
}

void Anim_Remove(void *);

u32 TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

static inline u8 Occupied(u32 *mask, s32 i)
{
    if (*mask & (1 << i))
        return TRUE;
    return FALSE;
}

s32 AnimatedBodyPool_Destroy(struct SceneScheduledEffectPool *pool)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (Occupied(&pool->occupied, i)) {
            struct SceneScheduledEffect *slot = &pool->slots[i];
            Anim_Remove(slot);
            if (slot->flags & 1)
                TerrainOverlay_QueueRemoveActor(&slot->body);
            SceneBody_Unregister(&slot->body);
        }
    }
    gAnimatedBodyPool = 0;
    return 0;
}

void SpriteEffectSet_Shutdown(void);
static void *const sStateSpriteStateHandlers[] = {
    SpriteEffectSet_Shutdown,
    SceneScheduledEffect_UpdateEntry,
    SceneScheduledEffect_FinalizeEntry,
};

s32 Callback_InvokeActor(void *, void *);

s32 StateSpritePool_Tick(struct SceneScheduledEffectPool *pool)
{
    struct SceneScheduledEffect *slots = pool->slots;
    s32 i;
    if (pool->occupied && !Engine_PauseBits(0x400) && !PlayerSlot_ReadStatus(0, 4)) {
        for (i = 0; i < 4; i++) {
            struct SceneScheduledEffect *slot = &slots[i];
            if (Occupied(&pool->occupied, i))
                Callback_InvokeActor(slot, sStateSpriteStateHandlers[slot->state]);
        }
    }
    return 0;
}

// confidence=low: allocates one of four 0x144-byte slots, recording its index at 0x13E.

struct SceneScheduledEffect *SceneScheduledEffect_Allocate(struct SceneScheduledEffectPool *pool)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (!Occupied(&pool->occupied, i)) {
            struct SceneScheduledEffect *slot = &pool->slots[i];
            pool->occupied |= 1 << i;
            slot->slot = i;
            return slot;
        }
    }
    return 0;
}

void SceneScheduledEffect_OnColliderContact(void)
{
}

static const struct ContactPosition sStateSpriteColliderSizeA = {48, 32, 220};
static const struct ContactPosition sStateSpriteColliderSizeB = {48, 32, 276};
static const struct ContactPosition sStateSpriteColliderSizeC = {48, 32, 384};

void Collider_Init(void *, u16, u32, u32, u32, void *, void *);

void Collider_SetCallback(void *, void *, void *);

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void SceneScheduledEffect_OnColliderContact(void);

void StateSprite_InitCollider(struct SceneScheduledEffect *sprite, s32 side, s32 type, s32 a, s32 b,
                              s32 c)
{
    struct ContactPosition size, offset;
    struct ContactCollider *collider;
    if (side == 0) {
        switch (type) {
            case 0:
                size = sStateSpriteColliderSizeA;
                break;
            case 1:
                size = sStateSpriteColliderSizeB;
                break;
            case 2:
                size = sStateSpriteColliderSizeC;
                break;
        }
        offset.x = 0;
        offset.y = 0;
        offset.z = size.z;
        side = 0x40;
    } else {
        switch (type) {
            case 0:
                size.x = sStateSpriteColliderSizeA.z;
                size.y = sStateSpriteColliderSizeA.y;
                size.z = sStateSpriteColliderSizeA.x;
                break;
            case 1:
                size.x = sStateSpriteColliderSizeB.z;
                size.y = sStateSpriteColliderSizeB.y;
                size.z = sStateSpriteColliderSizeB.x;
                break;
            case 2:
                size.x = sStateSpriteColliderSizeC.z;
                size.y = sStateSpriteColliderSizeC.y;
                size.z = sStateSpriteColliderSizeC.x;
                break;
        }
        offset.x = size.x;
        offset.y = 0;
        offset.z = 0;
        side = 0;
    }
    collider = &sprite->collider;
    Collider_Init(collider, 0, 0x2101, 0, 0x20, &size, &offset);
    Collider_SetAttackProperties(collider, a, b, 0x400200, 0x200004, c);
    Collider_SetPosition(collider, &sprite->position, 0);
    Collider_SetCallback(collider, SceneScheduledEffect_OnColliderContact, sprite);
    sprite->collider.direction = side;
}

extern const u8 gSpriteEffectKeyframes[];

void StateSprite_InitAnimation(struct SceneScheduledEffect *sprite, s32 type, s32 direction,
                               s32 variant)
{
    struct SceneScheduledEffectPool *pool = gAnimatedBodyPool;
    struct AnimSpriteResource *data;
    s32 index = direction * 3 + type * 9;
    sprite->animationIndex = index;
    sprite->variant = variant;
    sprite->active = 1;
    data = &pool->resource;
    AnimSprite_InitLinked(&sprite->animation, data, 13, 0, 1, 2, 0x78, &sprite->position);
    Anim_SetKeyframes(&sprite->animation, data, gSpriteEffectKeyframes[0x12], 2, 0);
    Anim_Step(&sprite->animation, data);
    sprite->animation.flags &= ~1;
}

void SceneBody_Init(struct SceneActorBody *, u32, struct ContactPosition *, u32, u32, void *);

void SceneBody_SetSprite(struct SceneActorBody *, struct ContactSwarmSprite *);

void TerrainOverlay_QueueAddActor(struct SceneActorBody *);

struct SceneScheduledEffect *SceneScheduledEffect_Create(const struct ContactPosition *position,
                                                         u32 id, s32 lifetime, u32 side, u32 type,
                                                         s32 variant, s32 x, s32 y, s32 z,
                                                         s32 delay, u32 flags)
{
    struct SceneScheduledEffect *effect;
    struct SceneActorBody *body;
    if (Engine_PauseBits(0x400))
        return 0;
    if (PlayerSlot_ReadStatus(0, 4))
        return 0;
    if (!gAnimatedBodyPool)
        return 0;
    effect = SceneScheduledEffect_Allocate(gAnimatedBodyPool);
    if (!effect)
        return 0;
    effect->position = *position;
    effect->lifetime = lifetime;
    effect->timer = 0;
    effect->delay = delay;
    effect->state = 1;
    body = &effect->body;
    SceneBody_Init(body, id, &effect->position, 0, 7, effect);
    SceneBody_SetSprite(body, &effect->sprite);
    effect->sprite.flags &= ~1;
    effect->flags = flags;
    if (flags & 1) {
        if (side == 0) {
            switch ((s32)type) {
                case 0:
                    body->position.z += 0x20 + sStateSpriteColliderSizeA.z;
                    break;
                case 1:
                    body->position.z += 0x64 + sStateSpriteColliderSizeB.z;
                    break;
                case 2:
                    body->position.z += 0xc8 + sStateSpriteColliderSizeC.z;
                    break;
            }
        } else {
            switch ((s32)type) {
                case 0:
                    body->position.x += 0x20 + sStateSpriteColliderSizeA.z;
                    break;
                case 1:
                    body->position.x += 0x64 + sStateSpriteColliderSizeB.z;
                    break;
                case 2:
                    body->position.x += 0xc8 + sStateSpriteColliderSizeC.z;
                    break;
            }
        }
        TerrainOverlay_QueueAddActor(body);
    }
    StateSprite_InitCollider(effect, side, type, x, y, z);
    StateSprite_InitAnimation(effect, side, type, variant);
    return effect;
}

void SceneScheduledEffect_LoadResource(struct SceneScheduledEffectPool *s)
{
    s->source = ScriptProc_Start(0xcb05, 0x1bc7);
    s->resource = *s->source;
    ResourceHeader_Relocate(&s->resource, s->source);
}

// confidence=low: registers the scheduled effect singleton, loads it and marks its four slots.

s32 SceneScheduledEffect_InitializeManager(struct SceneScheduledEffectPool *p)
{
    s32 i;
    gAnimatedBodyPool = p;
    SceneScheduledEffect_LoadResource(p);
    for (i = 0; i < 4; i++) {
        p->slots[i].slot = -1;
    }
    p->occupied = 0;
    return 0;
}

void SceneScheduledEffect_EnsureSingleton(void)
{
    struct SceneScheduledEffectPool *p;
    if (gAnimatedBodyPool == 0) {
        p = Task_Create(10, sizeof(*p));
        if (p != 0) {
            Task_SetCallbacks(p, (void (*)(void *))StateSpritePool_Tick,
                              (void (*)(void *))AnimatedBodyPool_Destroy);
            if (SceneScheduledEffect_InitializeManager(p) < 0)
                Task_Kill(p);
        }
    }
}

void SceneScheduledEffect_ResetSingleton(void)
{
    gAnimatedBodyPool = 0;
}

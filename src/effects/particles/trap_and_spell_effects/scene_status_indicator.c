#include "scene/collision/contact_position.h"
#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scene_status_indicator.h"
#include "scene/areas/area_effect_link.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "engine/engine_globals.h"
#include "engine/math/monster_particle_random.h"

/* ScriptedParticle_ResetSingleton: Clears the global pool pointer without removing sprites */

void ScriptedParticle_ResetSingleton(void)
{
    gScriptedParticlePool = 0;
}

/* ScriptedParticle_RunIdleHook: Empty hook beside the pool lifecycle functions; intended role is tentative */

void ScriptedParticle_RunIdleHook(void)
{
}

static inline u8 SceneStatusIndicator_TestMask(u32 *mask, s32 index)
{
    if (*mask & (1 << index))
        return TRUE;
    return FALSE;
}

struct SceneStatusIndicator *SceneStatusIndicator_Allocate(struct SceneStatusIndicatorManager *pool)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (!SceneStatusIndicator_TestMask(&pool->allocated, i)) {
            struct SceneStatusIndicator *entry = &pool->entries[i];

            pool->allocated |= 1 << i;
            entry->slotIndex = i;
            return entry;
        }
    }
    return NULL;
}

struct StatusSlot {
    u32 flags;
    u8 pad4[0x24];
    u16 state;
    u8 pad2A[2];
    u16 reset, timer;
};

struct StatusPlayer {
    u8 unknown0[0x448];
    u32 flags;
    u8 unknown44C[0x534 - 0x44C];
    u16 interactionMode;
    u8 unknown536[2];
    u16 passageState;
};

static inline u8 PlayerInMode(struct StatusPlayer *p)
{
    if (p) {
        u32 value = p->passageState;
        u32 active = 0;
        if (value && p->interactionMode == 4)
            active = 1;
        return active;
    }
    return 0;
}

static inline u8 GlobalMode(void)
{
    u32 value = gPlayerPassageState;
    u32 active = 0;
    if (value && gPlayerInteractionMode == 4)
        active = 1;
    return active;
}

static inline u32 TestMask(u32 *p, u32 mask)
{
    return *p & mask;
}

// confidence=low: blinks an indicator for the selected player's active mode.

void SceneStatusIndicator_UpdateBlink(void *owner, struct StatusSlot *p)
{
    struct StatusSlot *sprite = p;
    u32 active = 0;
    if (p->reset)
        p->reset = 0;
    if (gEngineFlags & 0x800) {
        s32 local;
        if (gLinkSession && (local = gLinkSession->localPlayer) >= 0) {
            if (!PlayerInMode((struct StatusPlayer *)gPlayers[local]))
                goto checkActive;
            goto show;
        }
    } else {
        if (gWeatherCollisionTimer > 0 ||
            (gPlayers[0] && TestMask(&((struct StatusPlayer *)gPlayers[0])->flags, 16)) ||
            GlobalMode())
            active = 1;
    }
checkActive:
    if (active) {
    show:
        if (!(p->state & 1)) {
            sprite->flags &= ~1;
            p->state |= 1;
        }
        if (p->timer) {
            p->timer--;
            return;
        }
        {
            u32 flags = p->flags;
            if (flags & 1)
                flags &= ~1;
            else
                flags |= 1;
            p->flags = flags;
        }
    } else {
        sprite->flags |= 1;
        p->state &= ~1;
    }
    p->timer = 38;
}

#define gEffectPool gSceneStatusIndicatorManager

void Effect_Remove(void *);

void EffectPool_ReleaseSlot(void *unused, struct SceneStatusIndicator *effect)
{
    struct SceneStatusIndicatorManager *pool;
    s32 slot;
    if (effect->reset)
        effect->reset = 0;
    pool = gSceneStatusIndicatorManager;
    slot = effect->slotIndex;
    pool->allocated &= ~(1 << slot);
    effect->active = 0;
    Effect_Remove(effect);
    effect->slotIndex = -1;
    effect->state = 0;
}

struct SceneStatusIndicatorManager *BlinkingEffect_EnsurePool(void);

struct SceneStatusIndicator *SceneStatusIndicator_Allocate(struct SceneStatusIndicatorManager *);

void ParticleSprite_Initialize(struct SceneStatusIndicator *, void *, u32);

void Effect_SetOrigin(struct SceneStatusIndicator *, s32, s32);

void SpriteDrawable_SelectTileFrame(struct SceneStatusIndicator *, void *, u32);

struct SceneStatusIndicator *
SceneStatusIndicator_Create(struct SceneStatusIndicatorPosition *position)
{
    struct SceneStatusIndicatorManager *manager = gSceneStatusIndicatorManager;
    struct SceneStatusIndicator *entry;
    if (!manager) {
        manager = BlinkingEffect_EnsurePool();
        if (!manager)
            return 0;
    }
    entry = SceneStatusIndicator_Allocate(manager);
    if (!entry)
        return 0;
    entry->active = 1;
    entry->state = 0;
    entry->blinkTimer = 0;
    entry->reset = 1;
    entry->position.packed = *position;
    entry->position.vector.y += 30;
    ParticleSprite_Initialize(entry, manager->resource, 0);
    Effect_SetOrigin(entry, -8, -8);
    SpriteDrawable_SelectTileFrame(entry, manager->resource, 52);
    entry->flags |= 1;
    entry->mode = 1;
    return entry;
}

static void *sSceneStatusIndicatorHandlers[] = {
    ScriptedParticle_RunIdleHook,
    SceneStatusIndicator_UpdateBlink,
    EffectPool_ReleaseSlot,
};

s32 SceneStatusIndicator_UpdateManager(struct SceneStatusIndicatorManager *manager)
{
    struct SceneStatusIndicator *entries = manager->entries;
    s32 i;

    if (!manager->allocated)
        return 0;
    for (i = 0; i < 12; i++) {
        if (SceneStatusIndicator_TestMask(&manager->allocated, i))
            sub_08249240(manager, &entries[i], sSceneStatusIndicatorHandlers[entries[i].active]);
    }
    return 0;
}

u32 BlinkingEffect_DestroyPool(struct SceneStatusIndicatorManager *manager)
{
    s32 i;
    for (i = 0; i < 12; i++) {
        if (SceneStatusIndicator_TestMask(&manager->allocated, i))
            Effect_Remove(&manager->entries[i]);
    }
    gSceneStatusIndicatorManager = 0;
    return 0;
}

s32 BlinkingEffect_InitPool(struct SceneStatusIndicatorManager *manager)
{
    manager->resource = AnimData_FindEntry(0x1C1A);
    manager->allocated = 0;
    gSceneStatusIndicatorManager = (u32)manager;
    return 0;
}

s32 BlinkingEffect_InitPool(struct SceneStatusIndicatorManager *);

s32 SceneStatusIndicator_UpdateManager(struct SceneStatusIndicatorManager *);

u32 BlinkingEffect_DestroyPool(struct SceneStatusIndicatorManager *);

struct SceneStatusIndicatorManager *BlinkingEffect_EnsurePool(void)
{
    struct SceneStatusIndicatorManager *manager;

    if (gSceneStatusIndicatorManager != 0)
        return (struct SceneStatusIndicatorManager *)gSceneStatusIndicatorManager;
    manager = Task_Create(10, sizeof(*manager));
    if (manager != 0) {
        Task_SetCallbacks(manager, (void (*)(void *))SceneStatusIndicator_UpdateManager,
                          (void (*)(void *))BlinkingEffect_DestroyPool);
        if (BlinkingEffect_InitPool(manager) < 0) {
            Task_Kill(manager);
            return NULL;
        }
    }
    return manager;
}

void BlinkingEffect_ResetSingleton(void)
{
    gSceneStatusIndicatorManager = 0;
}

/* BlinkingEffect_RunIdleHook: Empty hook beside the effect pool lifecycle functions; intended role is tentative */

void BlinkingEffect_RunIdleHook(void)
{
}

#define BouncingParticle_ShowSprite Sprite_LinkToList

#define BouncingParticle_HideSprite Sprite_UnlinkFromList

struct BurstSpark {
    u32 flags;
    u8 queued, pad5[2], priority;
    u8 pad8[4];
    void *animation;
    u16 frame;
    u8 pad12[0xA];
    struct ContactPosition position;
    u8 pad24[8];
    struct ContactPosition velocity;
    u8 direction;
    s8 delay;
    u16 stepInterval, age;
    u8 pad3A[2], state, frameShift, slotIndex, allocated;
};

struct BurstSparkPool {
    u8 pad0[0x18];
    u8 animation[0x1C];
    u8 unknown34[4];
    struct BurstSpark entries[128];
};

s32 Mod(s32, s32);

void Sprite_LinkToList(struct BurstSpark *, s32);

void Sprite_UnlinkFromList(struct BurstSpark *, u32);

void BouncingParticle_Update(void *unused, void *context)
{
    struct BurstSpark *particle = context;
    s32 frame;
    if (particle->delay > 0) {
        particle->delay--;
    } else {
        if (particle->delay == 0)
            particle->delay = -1;
        particle->age++;
        frame = particle->age >> particle->frameShift;
        if (frame == 6) {
            particle->state = 2;
        } else if (Mod(particle->age, particle->stepInterval)) {
            if (particle->queued)
                Sprite_UnlinkFromList(particle, 0);
        } else {
            if (!particle->queued)
                Sprite_LinkToList(particle, 0);
            particle->position.x += particle->velocity.x;
            particle->position.y += particle->velocity.y;
            particle->position.z += particle->velocity.z;
            particle->velocity.x = particle->velocity.x >> 1;
            particle->velocity.z = particle->velocity.z >> 1;
            particle->frame = frame;
        }
    }
}

void BurstSpark_ReleaseSlot(u32 unused, struct BurstSpark *p)
{
    if (p->queued)
        Sprite_Remove(p);
    p->state = 0;
    Memory_Clear(p, sizeof(*p));
}

struct BurstSpark *BurstSpark_AllocateSlot(struct BurstSparkPool *pool)
{
    s32 i;
    for (i = 0; i < 128; i++) {
        struct BurstSpark *entry = &pool->entries[i];
        if (entry->allocated != 1) {
            entry->slotIndex = i;
            entry->allocated = 1;
            return entry;
        }
    }
    return NULL;
}

extern const s16 gSineTable[];

struct BurstSparkPool *BurstSpark_EnsurePool(void);

void Sprite_InitUnlinked(void *, void *, s32);

static inline s32 Truncate(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

// confidence=low: creates a randomized radial spark with optional palette selection.

s32 BurstSpark_Create(const struct ContactPosition *position, s32 priority, s32 delay,
                      s32 direction, s32 speed, s32 mode, s32 palette)
{
    struct BurstSparkPool *pool;
    struct BurstSpark *p, *sprite;
    struct ContactPosition *velocity;
    if (!position)
        return 0;
    pool = gBurstSparkPool;
    if (!pool) {
        pool = BurstSpark_EnsurePool();
        if (!pool)
            return 0;
    }
    p = BurstSpark_AllocateSlot(pool);
    if (!p)
        return 0;
    sprite = p;
    Sprite_InitUnlinked(sprite, pool->animation, 0);
    sprite->frame = 0;
    sprite->flags &= ~1;
    sprite->priority = priority;
    sprite->position = *position;
    sprite->state = 1;
    sprite->age = 0;
    sprite->direction = direction;
    sprite->delay = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + delay;
    sprite->stepInterval = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 1;
    velocity = &sprite->velocity;
    velocity->x = Truncate(gSineTable[(direction + 64) & 255] * speed);
    velocity->y = 0;
    velocity->z = Truncate(gSineTable[direction & 255] * speed);
    p->velocity.y = ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 31;
    p->frameShift = mode;
    if (palette > 0)
        AnimData_SelectPaletteBank(sprite->animation, palette + 0x153);
    return 0;
}

static void *sEffectPoolUpdateCallbacks[] = {
    BlinkingEffect_RunIdleHook,
    BouncingParticle_Update,
    BurstSpark_ReleaseSlot,
};

s32 sub_08249240(void *, void *, void *);

s32 EffectPool_UpdateActive(struct BurstSparkPool *pool)
{
    void **callbacks = sEffectPoolUpdateCallbacks;
    struct BurstSpark *effect = pool->entries;
    u8 *state = &effect->state;
    s32 i;

    for (i = 127; i >= 0; i--) {
        if (state[3] == 1)
            sub_08249240(pool, effect, callbacks[state[0]]);
        effect++;
        state += 0x40;
    }
    return 0;
}

u32 BurstSpark_DestroyPool(struct BurstSparkPool *pool)
{
    s32 i;

    for (i = 0; i < 128; i++) {
        if (pool->entries[i].allocated == 1 && pool->entries[i].queued)
            Sprite_Remove(&pool->entries[i]);
    }
    gBurstSparkPool = NULL;
    return 0;
}

s32 BurstSpark_InitPool(struct BurstSparkPool *pool)
{
    AnimData_Load(pool->animation, 0x8639);
    gBurstSparkPool = pool;
    return 0;
}

s32 BurstSpark_InitPool(struct BurstSparkPool *);

s32 EffectPool_UpdateActive(struct BurstSparkPool *);

u32 BurstSpark_DestroyPool(struct BurstSparkPool *);

struct BurstSparkPool *BurstSpark_EnsurePool(void)
{
    struct BurstSparkPool *pool;

    if (gBurstSparkPool != 0)
        return gBurstSparkPool;
    pool = Task_Create(10, sizeof(*pool));
    if (pool != 0) {
        Task_SetCallbacks(pool, (void (*)(void *))EffectPool_UpdateActive,
                          (void (*)(void *))BurstSpark_DestroyPool);
        if (BurstSpark_InitPool(pool) < 0) {
            Task_Kill(pool);
            return NULL;
        }
    }
    return pool;
}

void BurstSpark_ResetSingleton(void)
{
    gBurstSparkPool = 0;
}

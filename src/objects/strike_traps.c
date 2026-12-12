#include "objects/collision_controller.h"
#include "scene/actor/scene_actor_status.h"
#include "effects/sprites/sprite_effect_controller.h"
#include "system/clock/sun_clock.h"
#include "player/player_slot_status.h"
#include "effects/scene/effect_part.h"

static inline void StrikeTrap_SetManager(struct CollisionManager *manager)
{
    gCollisionManager = manager;
}

void StrikeTrap_ClearGlobal(void)
{
    gCollisionManager = NULL;
}

struct CollisionSlot *StrikeTrap_FindFreeSlot(struct CollisionManager *manager)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        if (!manager->slots[i].active)
            return &manager->slots[i];
    }
    return 0;
}

static inline void StrikeTrap_SetMode(struct CollisionSlot *slot, u32 mode)
{
    slot->mode = mode;
    slot->timer = 0;
    slot->entered = 1;
}

void StrikeTrap_ReceiveHit(struct SceneCollider *collider, struct CollisionOther *other,
                           struct CollisionSlot *slot)
{
    if (!SceneCollider_ReadReactionFlags(collider, 0x4000) &&
        !SceneCollider_ReadContactFlags(collider, 0xe00)) {
        other->hit = 1;
        StrikeTrap_SetMode(slot, 1);
        slot->collider.state |= 4;
    }
}

s32 StrikeTrap_InitSlot(struct CollisionManager *manager, struct CollisionSlot *slot)
{
    struct SceneExtent scale, offset;
    scale.x = 30;
    scale.y = 320;
    scale.z = 30;
    offset.x = 0;
    offset.y = 160;
    offset.z = 0;
    Collider_Init(&slot->collider, 0, 0x4020, 0, 16, &scale, &offset);
    Collider_SetCallback(&slot->collider, StrikeTrap_ReceiveHit, slot);
    Collider_Refresh(&slot->collider);
    ParticleSprite_Initialize(&slot->sprite.draw, manager->graphics.draw, 1);
    SpriteDrawable_SelectTileFrame(&slot->sprite.draw, manager->graphics.draw, 12);
    Effect_SetOrigin(&slot->sprite.draw, -8, -8);
    slot->active = 1;
}

u32 StrikeTrap_RemoveSlot(struct CollisionManager *manager, struct CollisionSlot *slot)
{
    Effect_Remove(&slot->sprite.draw);
    Collider_Remove(&slot->collider);
    return slot->active = 0;
}

void StrikeTrap_UpdateIdleAnimationPaused(u32 x, struct CollisionSlot *slot)
{
    if (slot->entered != 0) {
        slot->entered = 0;
        slot->sprite.draw.flags |= 1;
    }
}

static inline u8 stateMode(void)
{
    struct Player *a = gPlayers[0];
    if (a) {
        u32 active = a->active;
        s32 yes = 0;
        if (active && a->sceneMode == 4)
            yes = 1;
        return yes;
    }
    return 0;
}

static inline bool32 globalMode(void)
{
    if (gPlayerPassageState && gPlayerInteractionMode == 4)
        return TRUE;
    return FALSE;
}

static inline u32 randomDelay(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    {
        u32 offset = gRandomIndex * 2;
        u32 value;
        value = *(u16 *)(offset + RANDOM_TABLE_ADDR);
        value &= 127;
        value += 120;
        return value;
    }
}
void StrikeTrap_UpdateIdleAnimation(struct CollisionManager *manager, struct CollisionSlot *slot)
{
    u32 done;
    if (slot->entered) {
        slot->entered = 0;
        Effect_SetOrigin(&slot->sprite.draw, -4, -4);
        SpriteDrawable_SelectTileFrame(&slot->sprite.draw, manager->animationGraphics.draw, 0);
        Anim_SetSequence(&slot->anim, manager->idleResource, 8, 0, 0);
        slot->sprite.draw.flags &= ~1;
        slot->delay = randomDelay();
    }
    if (slot->sprite.draw.flags & 1) {
        if (slot->timer++ > slot->delay) {
            slot->timer = 0;
            slot->delay = randomDelay();
            Effect_SetOrigin(&slot->sprite.draw, -4, -4);
            SpriteDrawable_SelectTileFrame(&slot->sprite.draw, manager->animationGraphics.draw, 0);
            Anim_SetSequence(&slot->anim, manager->idleResource, 8, 0, 0);
            slot->sprite.draw.flags &= ~1;
        }
    } else {
        done = EffectPart_StepSequence(&slot->sprite.playback, manager->animationGraphics.frameData,
                                       &slot->anim);
        slot->done = done;
        if (done)
            slot->sprite.draw.flags |= 1;
    }
}

void StrikeTrap_UpdateHitDelayAnimation(u32 x, struct CollisionSlot *slot)
{
    if (slot->entered != 0)
        slot->entered = 0;
    if (slot->timer++ > 30) {
        StrikeTrap_SetMode(slot, 2);
    }
}

void StrikeTrap_UpdateHitAnimation(struct CollisionManager *manager, struct CollisionSlot *slot)
{
    u32 done;
    struct SceneExtent spread;
    if (slot->entered) {
        slot->entered = 0;
        slot->sprite.draw.flags &= ~1;
        Effect_SetOrigin(&slot->sprite.draw, -8, -8);
        SpriteDrawable_SelectTileFrame(&slot->sprite.draw, manager->graphics.draw, 0);
        Anim_SetSequence(&slot->anim, manager->hitResource, 0, 0, 0);
        Sound_PlaySongChecked(290);
    }
    if (slot->anim.index == 1 && slot->anim.elapsed == 0)
        slot->sprite.draw.position.y += 16;
    if (slot->anim.index == 2 && slot->anim.elapsed == 0)
        slot->sprite.draw.position.y -= 16;
    if (slot->anim.index == 4 && slot->anim.elapsed == 0) {
        spread.x = 10;
        spread.y = 10;
        spread.z = 10;
        EffectManager_SpawnParticles(slot->particleCount, slot->effectType | 16, slot->amount,
                                     &slot->sprite.draw.position, &spread, slot->timerBase,
                                     slot->timerRange);
        if (slot->effectType == 2)
            Sound_PlaySongChecked(696);
        else
            Sound_PlaySongChecked(285);
    }
    done =
        EffectPart_StepSequence(&slot->sprite.playback, manager->graphics.frameData, &slot->anim);
    slot->done = done;
    if (done) {
        slot->finished = 1;
        slot->sprite.draw.flags |= 1;
    }
}
static void *sStrikeTrapStateCallbacks[2][3] = {
    {StrikeTrap_UpdateIdleAnimationPaused, StrikeTrap_UpdateHitDelayAnimation,
     StrikeTrap_UpdateHitAnimation},
    {StrikeTrap_UpdateIdleAnimation, StrikeTrap_UpdateHitDelayAnimation,
     StrikeTrap_UpdateHitAnimation},
};

s32 StrikeTrap_UpdateAll(struct CollisionManager *manager)
{
    s32 paused = 0;
    s32 i;

    if (gSunClock.phase == 4 || gSunClock.phase == 5 || gSunClock.phase == 0 ||
        ActorStatus_EnvironmentPaletteActive(0)) {
        paused = 1;
        if (manager->paused == 0)
            for (i = 0; i < 16; i++) {
                struct CollisionSlot *slot = &manager->slots[i];
                if (slot->mode == 0)
                    StrikeTrap_SetMode(slot, 0);
            }
    } else if (manager->paused == 1)
        for (i = 0; i < 16; i++) {
            struct CollisionSlot *slot = &manager->slots[i];
            if (slot->mode == 0)
                StrikeTrap_SetMode(slot, 0);
        }
    manager->paused = paused;
    for (i = 0; i < 16; i++) {
        struct CollisionSlot *slot = &manager->slots[i];
        if (slot->active) {
            if (slot->finished)
                StrikeTrap_RemoveSlot(manager, slot);
            else {
                slot->done = 0;
                sub_08249240(manager, slot, sStrikeTrapStateCallbacks[paused][slot->mode]);
            }
        }
    }
    return 0;
}

s32 StrikeTrap_DestroyManager(struct CollisionManager *manager)
{
    struct CollisionSlot *slot = manager->slots;
    s32 i;
    for (i = 15; i >= 0; i--) {
        if (slot->active != 0)
            StrikeTrap_RemoveSlot(manager, slot);
        slot++;
    }
    StrikeTrap_SetManager(NULL);
    return 0;
}

// confidence=low: whether the traps stay paused (sun phase, weather and player state).
static inline bool32 StrikeTrap_ShouldPause(void)
{
    if (gSunClock.phase == 4 || gSunClock.phase == 5 || gSunClock.phase == 0)
        return TRUE;
    if (gEngineFlags & 2048)
        return stateMode();
    if (gWeatherCollisionTimer > 0)
        return TRUE;
    if (gPlayers[0] && Player_ReadStatusBits(&gPlayers[0]->actionFlags, 16))
        return TRUE;
    return globalMode();
}
s32 StrikeTrap_InitManager(struct CollisionManager *manager, void *owner)
{
    StrikeTrap_SetManager(manager);
    if (StrikeTrap_ShouldPause())
        manager->paused = 1;
    else
        manager->paused = 0;
    manager->graphics.draw = AnimData_FindEntry(0x1c1a);
    manager->animationGraphics.draw = AnimData_FindEntry(0x1c1c);
    manager->hitResource = ScriptProc_Start(0x922e, 0xd1b8);
    manager->idleResource = ScriptProc_Start(0x922e, 0xd41f);
    return 0;
}

struct CollisionManager *StrikeTrap_CreateManager(void *owner, u32 unused)
{
    struct CollisionManager *p = Task_Create(10, sizeof(*p));
    if (p != 0) {
        Task_SetCallbacks(p, StrikeTrap_UpdateAll, StrikeTrap_DestroyManager);
        if (StrikeTrap_InitManager(p, owner) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

s32 StrikeTrap_ScriptCreate(void)
{
    struct ContactPosition position;
    struct CollisionManager *manager = gCollisionManager;
    struct CollisionSlot *slot;
    if (!manager) {
        manager = StrikeTrap_CreateManager(0, 0);
        if (!manager)
            return -1;
    }
    slot = StrikeTrap_FindFreeSlot(manager);
    if (!slot)
        return -1;
    Memory_Clear(slot, sizeof(*slot));
    slot->id = Script_GetKeywordValue('n', 0);
    slot->effectType = Script_GetKeywordValue('t', 0);
    slot->particleCount = Script_GetKeywordValue('b', 0);
    slot->done = 0;
    slot->mode = 0;
    slot->timer = 0;
    slot->entered = 1;
    slot->delay = 0;
    slot->finished = 0;
    StrikeTrap_InitSlot(manager, slot);
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    Collider_SetPosition(&slot->collider, &position, 0);
    slot->sprite.draw.position = position;
    slot->sprite.draw.position.y += 230;
    if (Script_SeekToKeyword('s')) {
        slot->amount = Script_GetValue();
        slot->timerBase = Script_GetValue();
        slot->timerRange = Script_GetValue();
    } else {
        slot->amount = 50;
        slot->timerBase = 600;
        slot->timerRange = 100;
    }
    return 0;
}

s32 StrikeTrap_ScriptGetActiveCount(void)
{
    u8 reference[8];
    s32 count;
    struct CollisionManager *manager;
    s32 i;
    struct CollisionSlot *slot;
    manager = gCollisionManager;
    count = 0;
    if (manager != 0) {
        slot = manager->slots;
        for (i = 0xF; i >= 0; i--) {
            if (slot->active != 0)
                count++;
            slot++;
        }
    }
    Script_ReadReference(reference);
    Script_WriteReferenceValue(reference, 0, count);
    return count;
}

void StrikeTrap_ScriptRemoveAll(void)
{
    struct CollisionManager *manager = gCollisionManager;
    s32 i;
    struct CollisionSlot *slot;
    if (manager == 0)
        return;
    slot = manager->slots;
    for (i = 0xF; i >= 0; i--) {
        if (slot->active != 0)
            StrikeTrap_RemoveSlot(manager, slot);
        slot++;
    }
}

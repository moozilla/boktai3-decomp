#include "global.h"
#include "link/wireless/scene_pool.h"
#include "engine/math/scene_vec_polar.h"
#include "scene/actor/actor_stats.h"

typedef void (*ScenePoolStateFunc)(struct ScenePoolManager *, struct ScenePoolActor *,
                                   struct ScenePoolEntry *, u32);
extern ScenePoolStateFunc gUnk_0860585C[];

void ScenePool_ApplyMotionControls(struct ScenePoolActor *, struct ScenePoolEntry *);
s32 Callback_InvokeActor(void *, void *);
void ScenePool_ClampMotionSpeeds(void *);
s32 Div(s32, s32);
void Actor_ClampMovementSpeed(void *);
s32 Math_Atan2(s32, s32);
void Terrain_ResolveActorMotion(void *);
void Character_GetHeightAdjustedPosition(void *, struct ContactPosition *);
void SpatialIndex_SetPosition(void *, int, int, int);
void ScenePool_UpdateProximityCollider(struct ScenePoolActor *);
void ScenePool_UpdateActorDrawablePosition(struct ScenePoolActor *);
void CharacterModel_UpdateAccessoryAnimations(void *);
s32 Anim_Step(void *, void *);
s32 CharacterModel_GetPrimaryPaletteIndex(void *);
void ActorAction_TickRecovery(void *, s32);
s32 ScenePool_UpdateProximityCooldown(struct ScenePoolActor *);
void ModifierAction_SpawnBurst(void *, s32);
void PalFade_Start(void *, s32, u16, u32, u32, u32, u32, u32);
void ActorStats_ApplyPendingDamage(void *);
void ActorParticles_UpdateEmitter(void *, void *, u32);
void PalFade_Update(void *);
void CharacterModel_SetAnimationFlags(void *, int);
void CharacterModel_ClearAnimationFlags(void *, int);
void ActorMarkerPool_HideMarker(int);
void ActorMarkerPool_ShowMarker(int);
u8 ScenePool_IsNearPrimaryPlayer(struct ScenePoolActor *);
void SpatialIndex_InsertEntry(void *);
void ScenePool_ResetProximityContact(struct ScenePoolActor *);
void Character_UpdateTimedEffect(void *);
void ActorParticles_SpawnImpactBurst(void *);

#define ACTOR_OFFSET(member) ((u32) & ((struct ScenePoolActor *)0)->member)

struct ByteValue {
    u8 value;
};

static inline u8 TestBit(struct ScenePoolActor *actor, u32 input)
{
    u32 mask = input;
    if (actor->flags5ee & mask)
        return 1;
    return 0;
}

static inline void ClearBits(struct ScenePoolActor *actor, const s32 input)
{
    u8 *value = &actor->flags5ee;
    s32 mask = input;
    ((struct ByteValue *)value)->value &= mask;
}

static inline u32 TestFlags(u32 *p, u32 input)
{
    u32 mask = input;
    return *p & mask;
}

static inline void ModifyFlags(u32 *p, u32 value, u32 set)
{
    u32 mask = value;
    if (set)
        *p |= mask;
    else
        *p &= mask;
}

// confidence=low: per-frame update of one occupied scene-pool actor slot: state dispatch, motion integration,
// spatial-index placement, proximity/damage effects and marker visibility.
void ScenePool_UpdateOccupiedActor(struct ScenePoolManager *manager, struct ScenePoolActor *slot,
                                   struct ScenePoolEntry *entry, u32 index)
{
    struct ScenePoolActor *actor = slot;
    struct ScenePoolActor *view = actor;
    s32 speed;
    s32 *speedB, *speedA, *vert;
    s32 *pprevZ;
    u32 *flags;
    s32 dx, dz, frames, lim;
    u32 above, below;
    s32 *pprevX, *ox, *i1, *i2;
    u16 *ph;
    struct ContactPosition position;
    u32 fieldOffset;
    s8 *earlyFrames;
    s32 *earlyForward;

    actor->stateFlags = 0;
    actor->controlFlags = 0;
    if (!TestFlags(&actor->stateFlags, 0x20) && (actor->boundsFlags & 0x800))
        ActorStats_SetDamageFlags(4, &actor->flags5ee);
    if (TestBit(view, 4)) {
        ClearBits(slot, ~6);
        ScenePool_EnterStateAndClearHistory(entry, 11);
    } else if (TestBit(slot, 2)) {
        ClearBits(slot, ~2);
        ScenePool_EnterStateAndClearHistory(entry, 10);
    }
    if (view->movementFlags & 2)
        view->lateralSpeed = 0;
    if (view->movementFlags & 1)
        view->verticalSpeed = 0;
    entry->direction = manager->playerPositions[entry->motionPhase][0] - slot->position.x;
    entry->unknown5c = manager->playerPositions[entry->motionPhase][2] - slot->position.z;
    if (entry->state <= 11)
        gUnk_0860585C[entry->state](manager, slot, entry, index);
    fieldOffset = ACTOR_OFFSET(motionLock);
    earlyFrames = (s8 *)((u8 *)actor + fieldOffset);
    if (*earlyFrames <= 0)
        ScenePool_ApplyMotionControls(slot, entry);
    Callback_InvokeActor(actor, actor->drain.callback);
    fieldOffset = ACTOR_OFFSET(forwardSpeed);
    earlyForward = (s32 *)((u8 *)actor + fieldOffset);
    *earlyForward -= 0x20;
    {
        u32 mask = 0x20;
        u32 *p = &slot->stateFlags;
        u32 value = *p & mask;
        flags = p;
        if (!value)
            ScenePool_ClampMotionSpeeds(actor);
    }
    actor->lateralSpeed = Div(actor->lateralSpeed * 90, 100);
    if (TestFlags(flags, 1)) {
        slot->forwardSpeed = 0;
        slot->lateralSpeed = 0;
        slot->forwardBias = 0;
        slot->unknownc8 = 0;
        *earlyFrames = 0;
    }
    fieldOffset = 0;
    speed = actor->forwardSpeed + actor->forwardBias;
    {
        s32 limit = 0xF000;
        speedA = &actor->forwardSpeed;
        speedB = &actor->forwardBias;
        if (speed > limit)
            speed = 0xF000;
    }
    actor->verticalSpeed += 0x200;
    frames = actor->motionLock;
    vert = &actor->verticalSpeed;
    if (frames > 0) {
        actor->steering += actor->impulse[0];
        actor->impulse[0] += Div(-actor->impulse[0], actor->motionLock);
        actor->impulse[1] += Div(-actor->impulse[1], actor->motionLock);
        actor->impulse[2] += Div(-actor->impulse[2], actor->motionLock);
        actor->motionLock--;
        ox = &actor->steering;
        i1 = &actor->impulse[1];
        i2 = &actor->impulse[2];
    } else {
        Memory_Clear(actor->impulse, 0x10);
        ox = &actor->steering;
        i1 = &actor->impulse[1];
        i2 = &actor->impulse[2];
    }
    Actor_ClampMovementSpeed(actor);
    actor->motionX = speed + *ox - actor->previousX;
    actor->motionY = *vert + *i1;
    actor->motionDisplacement = actor->lateralSpeed + *i2;
    dx = (*ox - actor->previousX) >> 12;
    dz = (actor->position.z - actor->previousZ) >> 12;
    lim = 0x3000;
    pprevX = &actor->previousX;
    pprevZ = &actor->previousZ;
    if (speed > lim)
        dx = 0x80;
    if (dx == 0 && dz == 0) {
        actor->heading = 0xFFFF;
        ph = &actor->heading;
    } else {
        actor->heading = (Math_Atan2(dx, dz) >> 5) << 5;
        ph = &actor->heading;
    }
    *pprevX = *ox;
    *pprevZ = actor->position.z;
    Terrain_ResolveActorMotion(actor);
    above = (u32) ~(actor->terrainHeightB >> 12) >> 31;
    below = (u32) ~(actor->restrictionMetric >> 12) >> 31;
    if (actor->unknown4 != actor->kind && (actor->unknown4 & 0x1000) && !(actor->kind & 0xF000) &&
        below <= 1 && above == 1) {
        s32 v = ((*speedA >> 10) + (*speedB >> 8)) >> 1;
        if (v < 4)
            v = 4;
        if (v > 0x12)
            v = 0x12;
        *vert -= v << 9;
        actor->movementFlags &= ~1;
    }
    Character_GetHeightAdjustedPosition(actor, &position);
    SpatialIndex_SetPosition(&actor->motionCollider, position.x, position.y, position.z);
    if ((s16)*ph < 0) {
        SpatialIndex_SetPosition(&actor->hitCollider, position.x, position.y, position.z);
    } else {
        struct SceneVec off;
        SceneVec_SetPolarXZ(&off, (s16)*ph, 20);
        SpatialIndex_SetPosition(&actor->hitCollider, position.x + off.x, position.y,
                                 position.z + off.z);
    }
    ScenePool_UpdateProximityCollider(slot);
    ScenePool_UpdateActorDrawablePosition(slot);
    CharacterModel_UpdateAccessoryAnimations(slot->model);
    if (entry->kind == 3) {
        u16 *timer = &actor->unknown308;
        u32 current = *timer;
        u16 t = current;
        if (t) {
            if (t == 1) {
                Anim_SetKeyframes(slot->model + 0x60, slot->model + 0x1E0, 9, 2, 0);
                current = *timer;
            }
            *timer = current - 1;
            Anim_Step(slot->model + 0x60, slot->model + 0x1E0);
        }
    }
    ActorAction_TickRecovery(actor, CharacterModel_GetPrimaryPaletteIndex(slot->model));
    if (TestFlags(flags, 0x10) && entry->kind == 3 && !entry->unknown3b &&
        ScenePool_UpdateProximityCooldown(slot)) {
        ModifierAction_SpawnBurst(actor, CharacterModel_GetPrimaryPaletteIndex(slot->model));
        slot->proximityCooldown = 480;
        entry->unknown3b = 0xF0;
    }
    if (entry->unknown3b) {
        u32 enable;
        entry->unknown3b--;
        actor->motionCollider.hit = 0;
        actor->unknown68 = 0;
        actor->unknown326 = 0;
        {
            enable = 1;
            ClearBits(actor, ~1);
        }
        if (entry->unknown3b == 0)
            PalFade_Start(actor, CharacterModel_GetPrimaryPaletteIndex(slot->model),
                          actor->recoveryValue, 0, 0, 0x10, enable, enable);
    }
    if (!(TestFlags(flags, 0x21))) {
        if (actor->motionCollider.hit)
            entry->idleFrame += actor->motionCollider.kind;
        ActorStats_ApplyPendingDamage(actor);
        ActorParticles_UpdateEmitter(actor, actor->colorEffect, actor->currentAmount);
    }
    PalFade_Update(actor);
    if (TestFlags(flags, 2)) {
        CharacterModel_SetAnimationFlags(slot->model, 1);
        ActorMarkerPool_HideMarker(slot->marker);
    } else {
        CharacterModel_ClearAnimationFlags(slot->model, 1);
        ActorMarkerPool_ShowMarker(slot->marker);
    }
    {
        u32 *visible;
        if (!(TestFlags(flags, 8))) {
            ModifyFlags(&slot->motionCollider.flags, ~1, 0);
            visible = &slot->motionCollider.flags;
        } else {
            ModifyFlags(&slot->motionCollider.flags, 1, 1);
            visible = &slot->motionCollider.flags;
        }
        if (!(TestFlags(flags, 4))) {
            u16 *hold;
            if (ScenePool_IsNearPrimaryPlayer(slot))
                SpatialIndex_InsertEntry(&slot->hitCollider);
            hold = (u16 *)&slot->motionCollider.hitTimer;
            if (*hold) {
                (*hold)--;
                *visible |= 1;
            } else {
                *visible &= ~1;
            }
        }
    }
    ScenePool_ResetProximityContact(slot);
    Character_UpdateTimedEffect(&actor->unknown68);
    if (!(TestFlags(flags, 0x20)) && (actor->movementFlags & 4))
        ActorParticles_SpawnImpactBurst(actor);
    entry->position = actor->position;
}

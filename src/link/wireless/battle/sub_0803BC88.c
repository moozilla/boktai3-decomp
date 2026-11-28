#include "link/wireless/scene_pool.h"
#include "scene/collision/spatial_index.h"
#include "engine/math/scene_vec_polar.h"
void ScenePool_InitActorAppearance(void *, struct ScenePoolEntry *, u32, u32);
void Terrain_ResolveActorMotion(void *);
void Character_GetHeightAdjustedPosition(void *, struct ContactPosition *);
void ScenePool_ResetProximityContact(void *);
void CharacterModel_ClearAnimationFlags(void *, u32);
void ScenePool_UpdateActorDrawablePosition(void *);
void CharacterPreview_InitializePalette(void *, void *, u8);
void Character_SetLowResourceColorEffect(void *, void *);
void ActorMarkerPool_ShowMarker(s32);
void Actor_ClampMovementSpeed(void *);

void sub_0803BC88(struct ScenePoolActor *actor, struct ScenePoolEntry *entry, u32 index)
{
    s32 speed;
    s32 dx, dz;
    struct ContactPosition position;
    u32 above, below;
    s32 lim;
    s32 mask;
    s32 heading;
    u32 h;
    s32 frames;
    s32 *pprevX, *pprevZ;
    u16 *ph;
    u32 *motion;
    struct SpatialEntry *contact;
    s32 *vert;
    s32 *ox, *i1, *i2;

    ScenePool_InitActorAppearance(actor, entry, entry->duration, 100);
    {
        s32 zero = 0;
        u32 duration = entry->duration;
        actor->timerA = zero;
        actor->timerB = zero;
        actor->currentAmount = duration;
    }
    actor->position = entry->position;
    speed = actor->forwardSpeed + actor->forwardBias;
    if (speed > 0xF000)
        speed = 0xF000;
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
    actor->motionX = *ox + speed - actor->previousX;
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
        s32 v = ((actor->forwardSpeed >> 10) + (actor->forwardBias >> 8)) >> 1;
        if (v < 4)
            v = 4;
        if (v > 0x12)
            v = 0x12;
        *vert -= v << 9;
        actor->movementFlags &= ~1;
    }
    Character_GetHeightAdjustedPosition(actor, &position);
    SpatialIndex_SetPosition(&actor->motionCollider, position.x, position.y, position.z);
    h = *ph;
    heading = (s16)h;
    motion = &actor->motionCollider.flags;
    if (heading < 0) {
        SpatialIndex_SetPosition(&actor->hitCollider, position.x, position.y, position.z);
        contact = &actor->hitCollider;
    } else {
        struct SceneVec off;
        SceneVec_SetPolarXZ(&off, (s16)*ph, 20);
        SpatialIndex_SetPosition(&actor->hitCollider, position.x + off.x, position.y,
                                 position.z + off.z);
        contact = &actor->hitCollider;
    }
    mask = ~1;
    *motion &= mask;
    Collider_SetContactParameter(contact, entry->parameter);
    ScenePool_ResetProximityContact(actor);
    if (entry->kind == 3) {
        actor->proximityCollider.flags &= mask;
    } else {
        u32 *flags = &actor->proximityCollider.flags;
        u32 bit = 1;
        *flags = bit | *flags;
    }
    CharacterModel_ClearAnimationFlags(actor->model, 1);
    ScenePool_UpdateActorDrawablePosition(actor);
    CharacterPreview_InitializePalette(&actor->unknown68, actor->model, actor->paletteState);
    Character_SetLowResourceColorEffect(actor->colorEffect, &actor->bodyAnimation);
    ActorMarkerPool_ShowMarker(actor->marker);
    actor->entryIndex = index;
}

#include "objects/roaming_object.h"
#include "objects/roaming_object_playback.h"
#include "engine/math/monster_particle_random.h"
#include "scene/motion/scene_actor_terrain.h"
#include "bosses/vanargand/vanargand_projectiles.h"

void RoamingObject_SteerWander(struct RoamingObject *owner);
void RoamingObject_FlashPalette(struct RoamingObject *owner);
void RoamingObject_ApplyImpulse(struct RoamingObject *owner);
static const struct RoamingStateTable sRoamingObjectStateCallbacks = {
    {RoamingObject_SteerWander, RoamingObject_FlashPalette, RoamingObject_ApplyImpulse}};

void RoamingObject_SetState(struct RoamingObject *owner, u16 state)
{
    struct RoamingStateTable table = sRoamingObjectStateCallbacks;
    owner->state = state;
    owner->flashCount = 0;
    owner->update = table.entries[owner->state];
}

s32 RoamingObject_OnDamage(struct SceneActorBody *source, u32 event, s32 amount)
{
    struct RoamingObject *owner = source->owner;
    if (event == 0) {
        if (owner->state != 2) {
            if (amount > 0) {
                struct ContactPackedVector offset;
                offset.x = 0;
                offset.y = 0;
                offset.z = 0;
                DamageNumberDisplay_Show(&owner->collider, amount, 0, &owner->body.position,
                                         &offset, 1);
            }
            RoamingObject_SetState(owner, 1);
        }
    } else if (event == 1) {
        owner->impulse = amount;
        {
            struct RoamingObjectListener *listener = &owner->listener;
            listener->flags |= 1;
        }
        RoamingObject_SetState(owner, 2);
    }
    return 1;
}

void RoamingObject_SteerWander(struct RoamingObject *owner)
{
    if (owner->body.direction != owner->targetAngle) {
        if ((((owner->targetAngle - owner->body.direction) + 256) & 255) <= 127) {
            owner->body.direction += 4;
        } else {
            owner->body.direction += 252;
        }
    }
    if (owner->turnTimer == 0) {
        owner->targetAngle = (ParticleRandom_ReadDirectSample(gRandomTable) & 3) << 6;
        owner->turnTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 63) + 120;
    } else {
        owner->turnTimer--;
    }
    Collider_SetPosition(&owner->collider, &owner->body.position, 0);
    Collider_Refresh(&owner->collider);
    owner->animation = 7;
}

void RoamingObject_FlashPalette(struct RoamingObject *owner)
{
    if (owner->flashCount <= 5)
        AnimData_SelectPaletteBank(&owner->graphics, 0x192);
    else
        AnimData_SelectPaletteBank(&owner->graphics, 0x193);
    owner->animation = 2;
    owner->flashCount++;
}

void RoamingObject_ApplyImpulse(struct RoamingObject *owner)
{
    owner->animation = 2;
    if (owner->impulse) {
        owner->body.motion.x += VanargandProjectile_Scale(
            owner->impulse * gSineTable[(owner->body.direction + 64) & 255]);
        owner->body.motion.z +=
            VanargandProjectile_Scale(owner->impulse * gSineTable[owner->body.direction]);
        owner->impulse = (owner->impulse * 3) >> 2;
    } else {
        owner->body.direction += 128;
        owner->targetAngle = owner->body.direction;
        {
            struct RoamingObjectListener *listener = &owner->listener;
            s32 mask = -2;
            listener->flags &= mask;
        }
        RoamingObject_SetState(owner, 0);
    }
}

void RoamingObject_UpdateAnimation(struct RoamingObject *owner)
{
    s32 angle = ((((owner->body.direction + 32) & 255) >> 6) + 1) & 3;
    s32 row;
    u32 mirror;
    if (angle > 1) {
        row = 3 - angle;
        mirror = 1;
    } else {
        row = angle;
        mirror = 0;
    }
    Anim_SetSequence(&owner->sequence, owner->sequenceResource, owner->animation, (u8)row, mirror);
    RoamingObject_StepPlayback(owner, &owner->sequence);
}

void RoamingObject_UpdateAnimation(struct RoamingObject *);

void Obj_StepPosition(void *);

u32 RoamingObject_Tick(struct RoamingObject *owner)
{
    owner->update(owner);
    RoamingObject_UpdateAnimation(owner);
    Obj_StepPosition(&owner->body);
    return 0;
}

s32 RoamingObject_Destroy(struct RoamingObject *owner)
{
    Sprite_Remove(&owner->sprite);
    SceneBody_Unregister(&owner->body);
    SceneLink_RemoveNode(&owner->listener);
    return 0;
}

u8 *TerrainModifiers_FindCellOverride(s32, s32);

void RoamingObject_InitializePosition(struct RoamingObject *owner)
{
    struct ContactPosition position;
    struct ContactPosition *at;
    if (Script_SeekToKeyword(0x70)) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    at = &position;
    position.y = SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(at), at);
    SceneBody_Init(&owner->body, owner->id, &position, 0, 7, owner);
}

void RoamingObject_InitHomeBounds(struct RoamingObject *owner)
{
    CellObject_Init(&owner->home, &owner->body.position);
    SceneBody_SetMovementProbe(&owner->body, &owner->home, 30, 30);
}

void RoamingObject_InitGraphics(struct RoamingObject *owner)
{
    AnimData_Load(&owner->graphics, 0x9247);
    Sprite_Init(&owner->sprite, &owner->graphics, 0);
    SceneBody_SetSprite(&owner->body, &owner->sprite);
    AnimData_SelectPaletteBank(&owner->graphics, 0x193);
    owner->sprite.position = owner->body.position;
    owner->sequenceResource = ScriptProc_Start(0x922E, 0x1DF8);
    owner->animation = 7;
    RoamingObject_UpdateAnimation(owner);
}

void RoamingObject_InitCollider(struct RoamingObject *owner)
{
    struct RoamingObjectExtent size, offset;
    struct ContactCollider *collider = &owner->collider;
    size.xy.first = 64;
    size.xy.second = 100;
    size.z.first = 64;
    offset.xy.first = 0;
    offset.xy.second = 100;
    offset.z.first = 0;
    Collider_Init(collider, 0, 0x2001, 0, 16, &size, &offset);
    Collider_SetAttackProperties(collider, 10, 30, 0, 0, 16);
    Collider_SetCallback(collider, 0, owner);
}

s32 RoamingObject_Initialize(struct RoamingObject *owner, u32 id, u32 argument)
{
    owner->id = id;
    RoamingObject_InitializePosition(owner);
    RoamingObject_InitHomeBounds(owner);
    RoamingObject_InitGraphics(owner);
    RoamingObject_InitCollider(owner);
    TargetRegistry_RegisterActor(&owner->listener, &owner->body, RoamingObject_OnDamage);
    RoamingObject_SetState(owner, 0);
    return 0;
}

struct RoamingObject *RoamingObject_Create(u32 id, u32 argument)
{
    struct RoamingObject *owner = Task_Create(8, sizeof(*owner));
    if (owner) {
        Task_SetCallbacks(owner, (void (*)(void *))RoamingObject_Tick,
                          (void (*)(void *))RoamingObject_Destroy);
        if (RoamingObject_Initialize(owner, id, argument) < 0) {
            Task_Kill(owner);
            return 0;
        }
    }
    return owner;
}

void RoamingObjectB_SteerWander(struct RoamingObject *owner);
void RoamingObjectB_FlashPalette(struct RoamingObject *owner);
void RoamingObjectB_ApplyImpulse(struct RoamingObject *owner);
static const struct RoamingStateTable sRoamingObjectBStateCallbacks = {
    {RoamingObjectB_SteerWander, RoamingObjectB_FlashPalette, RoamingObjectB_ApplyImpulse}};

void RoamingObjectB_SetState(struct RoamingObject *owner, u16 state)
{
    struct RoamingStateTable table = sRoamingObjectBStateCallbacks;
    owner->state = state;
    owner->flashCount = 0;
    owner->update = table.entries[owner->state];
}

s32 RoamingObjectB_OnDamage(struct ContactCollider *source, u32 event, s32 amount)
{
    struct RoamingObject *owner = source->owner;
    if (event == 0) {
        if (owner->state != 2) {
            if (amount > 0) {
                struct ContactPackedVector offset;
                offset.x = 0;
                offset.y = 0;
                offset.z = 0;
                DamageNumberDisplay_Show(&owner->collider, amount, 0, &owner->body.position,
                                         &offset, 1);
            }
            RoamingObjectB_SetState(owner, 1);
        }
    } else if (event == 1) {
        owner->impulse = amount;
        {
            struct RoamingObjectListener *listener = &owner->listener;
            listener->flags |= 1;
        }
        RoamingObjectB_SetState(owner, 2);
    }
    return 1;
}

void RoamingObjectB_SteerWander(struct RoamingObject *owner)
{
    if (owner->body.direction != owner->targetAngle) {
        if ((((owner->targetAngle - owner->body.direction) + 256) & 255) <= 127) {
            owner->body.direction += 4;
        } else {
            owner->body.direction += 252;
        }
    }
    if (owner->turnTimer == 0) {
        owner->targetAngle = (ParticleRandom_ReadDirectSample(gRandomTable) & 3) << 6;
        owner->turnTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 63) + 120;
    } else {
        owner->turnTimer--;
    }
    Collider_SetPosition(&owner->collider, &owner->body.position, 0);
    Collider_Refresh(&owner->collider);
    owner->animation = 7;
}

void RoamingObjectB_FlashPalette(struct RoamingObject *owner)
{
    if (owner->flashCount <= 5)
        AnimData_SelectPaletteBank(&owner->graphics, 0x192);
    else
        AnimData_SelectPaletteBank(&owner->graphics, 0x193);
    owner->animation = 2;
    owner->flashCount++;
}

void RoamingObjectB_ApplyImpulse(struct RoamingObject *owner)
{
    owner->animation = 2;
    if (owner->impulse) {
        owner->body.motion.x += VanargandProjectile_Scale(
            owner->impulse * gSineTable[(owner->body.direction + 64) & 255]);
        owner->body.motion.z +=
            VanargandProjectile_Scale(owner->impulse * gSineTable[owner->body.direction]);
        owner->impulse = (owner->impulse * 3) >> 2;
    } else {
        owner->body.direction += 128;
        owner->targetAngle = owner->body.direction;
        {
            struct RoamingObjectListener *listener = &owner->listener;
            s32 mask = -2;
            listener->flags &= mask;
        }
        RoamingObjectB_SetState(owner, 0);
    }
}

void RoamingObjectB_UpdateAnimation(struct RoamingObject *owner)
{
    s32 angle = ((((owner->body.direction + 32) & 255) >> 6) + 1) & 3;
    s32 row;
    u32 mirror;
    if (angle > 1) {
        row = 3 - angle;
        mirror = 1;
    } else {
        row = angle;
        mirror = 0;
    }
    Anim_SetSequence(&owner->sequence, owner->sequenceResource, owner->animation, (u8)row, mirror);
    RoamingObject_StepPlayback(owner, &owner->sequence);
}

void RoamingObjectB_UpdateAnimation(struct RoamingObject *);

u32 RoamingObjectB_Tick(struct RoamingObject *owner)
{
    owner->update(owner);
    RoamingObjectB_UpdateAnimation(owner);
    Obj_StepPosition(&owner->body);
    return 0;
}

s32 RoamingObjectB_Destroy(struct RoamingObject *owner)
{
    Sprite_Remove(&owner->sprite);
    SceneBody_Unregister(&owner->body);
    SceneLink_RemoveNode(&owner->listener);
    return 0;
}

void RoamingObjectB_InitializePosition(struct RoamingObject *owner)
{
    struct ContactPosition position;
    struct ContactPosition *at;
    if (Script_SeekToKeyword(0x70)) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    at = &position;
    position.y = SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(at), at);
    SceneBody_Init(&owner->body, owner->id, &position, 0, 7, owner);
}

void RoamingObjectB_InitHomeBounds(struct RoamingObject *owner)
{
    CellObject_Init(&owner->home, &owner->body.position);
    SceneBody_SetMovementProbe(&owner->body, &owner->home, 30, 30);
}

void RoamingObjectB_InitGraphics(struct RoamingObject *owner)
{
    AnimData_Load(&owner->graphics, 0x9247);
    Sprite_Init(&owner->sprite, &owner->graphics, 0);
    SceneBody_SetSprite(&owner->body, &owner->sprite);
    AnimData_SelectPaletteBank(&owner->graphics, 0x193);
    owner->sprite.position = owner->body.position;
    owner->sequenceResource = ScriptProc_Start(0x922E, 0x1DF8);
    owner->animation = 7;
    RoamingObjectB_UpdateAnimation(owner);
}

void RoamingObjectB_InitCollider(struct RoamingObject *owner)
{
    struct RoamingObjectExtent size, offset;
    struct ContactCollider *collider = &owner->collider;
    size.xy.first = 64;
    size.xy.second = 100;
    size.z.first = 64;
    offset.xy.first = 0;
    offset.xy.second = 100;
    offset.z.first = 0;
    Collider_Init(collider, 0, 0x2001, 0, 16, &size, &offset);
    Collider_SetAttackProperties(collider, 10, 30, 0, 0, 16);
    Collider_SetCallback(collider, 0, owner);
}

s32 RoamingObjectB_Initialize(struct RoamingObject *owner, u32 id, u32 argument)
{
    owner->id = id;
    RoamingObjectB_InitializePosition(owner);
    RoamingObjectB_InitHomeBounds(owner);
    RoamingObjectB_InitGraphics(owner);
    RoamingObjectB_InitCollider(owner);
    TargetRegistry_RegisterSceneActor(&owner->listener, &owner->collider, RoamingObjectB_OnDamage);
    RoamingObjectB_SetState(owner, 0);
    return 0;
}

struct RoamingObject *RoamingObjectB_Create(u32 id, u32 argument)
{
    struct RoamingObject *owner = Task_Create(8, sizeof(*owner));
    if (owner) {
        Task_SetCallbacks(owner, (void (*)(void *))RoamingObjectB_Tick,
                          (void (*)(void *))RoamingObjectB_Destroy);
        if (RoamingObjectB_Initialize(owner, id, argument) < 0) {
            Task_Kill(owner);
            return 0;
        }
    }
    return owner;
}

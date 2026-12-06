#include "link/wireless/scene_pool.h"
#include "scene/actor/scene_actor_style.h"
// Per-slot setup called by ScenePool_InitializeManager: collision volumes; style; part drawings; first motion step and terrain resolve; marker; action m

struct Sub0803CEE8Actor {
    u8 unk00[4];
    u32 terrainFlags;
    u32 previousTerrainFlags;
    u8 unk0C[4];
    struct ScenePoolVec32 position;
    s32 motion[3];
    u8 unk2C[0xC];
    s32 heightA;
    s32 heightB;
    u32 flags40;
    u8 unk44[4];
    struct SceneActorStyle style;
    u8 unk64[4];
    u8 unk68[0x48];
    u8 drain[0x10];
    s32 forwardBias;
    u8 unkC4[0x4E8];
    s32 forwardSpeed;
    s32 verticalSpeed;
    s32 lateralSpeed;
    u8 unk5B8[4];
    s32 previousX;
    u8 unk5C0[4];
    s32 previousZ;
    u8 unk5C8[4];
    s32 impulse[4];
    s32 offsetX;
    u8 unk5E0[0xC];
    s8 impulseFrames;
    u8 unk5ED[3];
    u16 heading;
    u8 unk5F2[2];
    void *selfPtr;
    u8 unk5F8[8];
    u8 model[0x250];
    s8 marker;
    u8 unk851[3];
    s32 index;
};

void WirelessObj_InitCollisionVolumes(void *);
void ActorSprite_InitPartDrawings(void *, void *, u32);
void CharacterModel_SetAnimationFlags(void *, int);
s32 Div(s32, s32);
void Modifier_InitDrainState(void *, void *, u16, u8);
void ActorStats_ConfigureScaledParameters(void *, int, int, int, int, int, int);
void CharacterModel_SetPrimaryAppearance(void *, void *);
void ActorMarkerPool_HideMarker(int);
void SceneActorStyle_Initialize(void *, int, int, int, int, int, int, u32, u32);
void ActorAction_InitializeMode(void *, void *, int);
void CharacterPreview_InitializePalette(void *, void *, u8);
void Terrain_ResolveActorMotion(void *);
void Actor_ClampMovementSpeed(void *);
void ScenePool_UpdateActorDrawablePosition(void *);

static inline void Wireless_SetStyle(u8 adjustedA, u8 adjustedC, u8 adjustedB, u8 parameterE,
                                     struct Sub0803CEE8Actor *actor)
{
    actor->style.adjustedA = adjustedA;
    actor->style.adjustedC = adjustedC;
    actor->style.adjustedB = adjustedB;
    {
        u8 *styleParameter = &actor->style.parameterE;
        *styleParameter = parameterE;
    }
}
// confidence=low: wireless scene actor setup; initializes model, style and drain state, steps the impulse decay, derives heading and actor terrain bounce, then clears the index.
int ScenePool_InitializeActor(void *unused, struct Sub0803CEE8Actor *actor)
{
    s32 frames;
    s32 limit;
    s32 speed;
    s32 dx, dz;
    s32 *previousX;
    s32 *previousZ;
    s32 *vert;
    s32 *ox;
    s32 *i1;
    s32 *i2;
    u32 above, below;

    WirelessObj_InitCollisionVolumes(actor);
    actor->selfPtr = actor;
    Wireless_SetStyle(0xC, 0x12, 6, 0, actor);
    ActorSprite_InitPartDrawings(actor, actor->model, 0x3D99);
    CharacterModel_SetAnimationFlags(actor->model, 1);

    speed = actor->forwardSpeed + actor->forwardBias;
    if (speed > 0xF000)
        speed = 0xF000;
    actor->verticalSpeed += 0x200;
    frames = actor->impulseFrames;
    vert = &actor->verticalSpeed;
    if (frames > 0) {
        actor->offsetX += actor->impulse[0];
        actor->impulse[0] += Div(-actor->impulse[0], actor->impulseFrames);
        actor->impulse[1] += Div(-actor->impulse[1], actor->impulseFrames);
        actor->impulse[2] += Div(-actor->impulse[2], actor->impulseFrames);
        actor->impulseFrames--;
        ox = &actor->offsetX;
        i1 = &actor->impulse[1];
        i2 = &actor->impulse[2];
    } else {
        Memory_Clear(actor->impulse, sizeof(actor->impulse));
        ox = &actor->offsetX;
        i1 = &actor->impulse[1];
        i2 = &actor->impulse[2];
    }

    Actor_ClampMovementSpeed(actor);
    actor->motion[0] = *ox + speed - actor->previousX;
    actor->motion[1] = *vert + *i1;
    actor->motion[2] = actor->lateralSpeed + *i2;

    dx = (*ox - actor->previousX) >> 12;
    dz = (actor->position.z - actor->previousZ) >> 12;
    limit = 0x3000;
    previousX = &actor->previousX;
    previousZ = &actor->previousZ;
    if (speed > limit)
        dx = 0x80;
    if (dx == 0 && dz == 0)
        actor->heading = 0xFFFF;
    else
        actor->heading = (Math_Atan2(dx, dz) >> 5) << 5;
    *previousX = *ox;
    *previousZ = actor->position.z;

    Terrain_ResolveActorMotion(actor);
    above = (u32) ~(actor->heightB >> 12) >> 31;
    below = (u32) ~(actor->heightA >> 12) >> 31;
    if (actor->terrainFlags != actor->previousTerrainFlags && (actor->terrainFlags & 0x1000) &&
        !(actor->previousTerrainFlags & 0xF000) && below <= 1 && above == 1) {
        s32 v = ((actor->forwardSpeed >> 10) + (actor->forwardBias >> 8)) >> 1;
        if (v < 4)
            v = 4;
        if (v > 0x12)
            v = 0x12;
        *vert -= v << 9;
        actor->flags40 &= ~1;
    }

    ScenePool_UpdateActorDrawablePosition(actor);
    Modifier_InitDrainState(actor->drain, actor->model + 0x20, 0x78, 0);
    ActorStats_ConfigureScaledParameters(actor, 0x1000, 0x2000, -0x2000, 0x2000, 0, 0x4000);
    CharacterModel_SetPrimaryAppearance(actor->model, &actor->position);
    ActorMarkerPool_HideMarker(actor->marker);
    SceneActorStyle_Initialize(&actor->style, 0, 0, 0, 0, 0, 0, 0x64, 0x64);
    ActorAction_InitializeMode(actor, actor, 0);
    CharacterPreview_InitializePalette(&actor->unk68, actor->model, 1);
    actor->index = -1;
    return 0;
}

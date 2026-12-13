#include "bosses/vanargand/scene_departure_display.h"
#include "engine/video/render.h"
#include "scene/camera/scene_camera.h"
#include "scene/actor/scene_actors.h"

void VanargandHead_InitSecondaryCollider(void *, s32);
void VanargandHead_InitCollider(struct DepartureActor *);
void VanargandHead_InitContactCollider(struct DepartureActor *, s32);
void VanargandHead_RegisterRenderCallback(struct DepartureActor *);
void VanargandHead_InitBackgroundAndMotion(struct DepartureActor *);
void VanargandHead_InitDisplaySprites(struct DepartureActor *);
void VanargandHead_InitResources(void *);
void *VanargandHead_CreateEffectPool(void);
s32 VanargandHead_IgnoreResponse(void);

static inline void SetResponse(s32 (*fn)(void), s32 (**slot)(void))
{
    *slot = fn;
}

s32 VanargandHead_InitFromScript(struct DepartureActor *actor, s32 id)
{
    s32 health = 2000;
    s32 extra = 100;
    s32 zero = 0;
    s32 slot = 7;
    struct DepartureActor *owner = actor;
    struct StateActor *base;
    s32 displayMode = 0;
    s32 startX = 0;
    bool32 hasStartX = FALSE;
    struct ContactPosition position;
    u8 *motionMode;
    s32 i;
    s32 fillIndex;
    u32 mask;

    if (Script_SeekToKeyword('e'))
        actor->setting = Script_GetValue();
    if (Script_SeekToKeyword('a')) {
        health = Script_GetValue();
        extra = Script_GetValue();
    }
    if (Script_SeekToKeyword('d')) {
        actor->parameterA = Script_GetValue();
        actor->parameterB = Script_GetValue();
        actor->parameterC = Script_GetValue();
        actor->parameterD = Script_GetValue();
    }
    if (Script_SeekToKeyword('w')) {
        actor->initialPosition.x = Script_GetValue();
        actor->initialPosition.y = Script_GetValue();
        actor->initialPosition.z = Script_GetValue();
    }
    if (Script_SeekToKeyword('M'))
        displayMode = Script_GetValue();
    if (Script_SeekToKeyword('p')) {
        startX = Script_GetValue();
        hasStartX = TRUE;
    }
    if (gSceneCamera)
        actor->cameraActive = 1;
    else
        actor->cameraActive = 0;

    base = (struct StateActor *)owner;
    SceneActors_Initialize(base, id, slot, &position, zero);
    base->savedFacing = zero;
    SceneActors_Register((struct StateActor *)actor, slot);
    owner->motionMode = Script_GetKeywordValue('i', 0);
    SetResponse(VanargandHead_IgnoreResponse, &owner->response);
    SceneActors_SetHealthLimits(base, health, health, extra);
    actor->healthSeventh = Div(health, 7);
    actor->healthTenth = Div(health, 10);

    VanargandHead_InitSecondaryCollider(actor, extra);
    VanargandHead_InitCollider(actor);
    VanargandHead_InitContactCollider(actor, extra);
    VanargandHead_RegisterRenderCallback(actor);
    VanargandHead_InitBackgroundAndMotion(actor);

    actor->effectGraphics = 0xEBF6;
    actor->sequenceResource = ScriptProc_Start(0x922E, 0xEBF6);
    actor->effectResource = 0x2E90;
    VanargandHead_InitDisplaySprites(actor);

    motionMode = &owner->motionMode;
    for (fillIndex = 0; fillIndex < 16; fillIndex++)
        actor->flashPalette[fillIndex] = 0x7FFF;
    VanargandHead_InitResources(actor);

    mask = 0x10;
    owner->actorFlags |= mask;
    if (*motionMode == 0)
        DepartureActor_StartPhase(owner, 0, 0, 5);
    else {
        if (hasStartX) {
            actor->screen.x = startX;
            actor->targetX = actor->screen.x;
            actor->targetMode = 1;
            DepartureActor_StartPhase(owner, 1, 0, 3);
        } else {
            actor->screen.x = 0;
            DepartureActor_StartPhase(owner, 1, 0, 2);
        }
        if (gSceneCamera)
            Sound_PlaySong(0x586);
    }

    actor->invincibilityTimer = 0;
    actor->effectPool = VanargandHead_CreateEffectPool();
    actor->fadeShift = 7;
    actor->fadeFrame = 1 << actor->fadeShift;

    if (*motionMode && displayMode > 0) {
        CpuSet(actor->fadeTo, gBgPaletteBank4, 0x40);
        AnimData_SelectPaletteBank(&actor->foregroundGraphics, 0x1F6);
        CpuSet(actor->foregroundGraphics.paletteData, actor->foregroundPalette, 16);
        AnimData_SelectPaletteBank(&actor->accentGraphics, 0x1F5);
        CpuSet(actor->accentGraphics.paletteData, actor->accentPalette, 16);
        actor->foregroundGraphics.paletteData = actor->foregroundPalette;
        actor->accentGraphics.paletteData = actor->accentPalette;
        actor->foregroundBank = 0x1F6;
        actor->accentBank = 0x1F5;
        actor->foreground.mode = 1;
        actor->accent.mode = 1;
        if (displayMode == 2) {
            actor->dispersalTimer = 60;
            actor->alternateLayer = 1;
        } else
            actor->alternateLayer = 0;
    } else {
        u16 *src = gBgPaletteBuffer;
        for (i = 0; i < 4; i++)
            CpuSet(src + 64 + i * 16, actor->savedPalettes[i], 16);
        actor->foregroundBank = 3;
        actor->accentBank = 2;
    }

    actor->phaseTimer2 = 0;
    return 0;
}

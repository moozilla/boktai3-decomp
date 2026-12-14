#include "global.h"
#include "gba/gba.h"
#include "bosses/vanargand/scene_departure_display.h"

void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, u32 *);
void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);
void Bg_SetPriority(u32, u32);

void VanargandHead_InitBackgroundAndMotion(struct DepartureActor *actor)
{
    s32 kind = actor->cameraActive;
    struct Scratch {
        u32 fill, value;
    } scratch;
    struct ContactPosition *screen;
    u32 control = 0x05000002;
    void *script;
    if (kind) {
        Bg_ClearTilemap(1);
        actor->backgroundResource = (u32)(script = ScriptProc_Start(0xC091, 0x42FF));
        scratch.value = 0;
        Bg_SetupLayers(3, 0, script, 0, 0, 1, &scratch.value);
        BgGfx_LoadTilemapSimple(1, 0, 0, 0, 0x60);
    } else {
        Bg_ClearTilemap(3);
        actor->backgroundResource = (u32)(script = ScriptProc_Start(0xC091, 0x42FF));
        scratch.value = kind;
        Bg_SetupLayers(2, 0, script, 0, kind, 1, &scratch.value);
        Bg_SetPriority(3, 2);
        BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0x60);
    }
    CpuSet((u8 *)ScriptProc_Start(0x92B3, 0xB499) + 0x94, actor->fadeFrom, 0x40);
    CpuSet((u8 *)ScriptProc_Start(0x92B3, 0xDDFB) + 0x94, actor->fadeTo, 0x40);
    actor->position.x = 0xFFF9C000;
    actor->position.y = 0;
    actor->position.z = 0x1C000;
    screen = &actor->screen;
    scratch.fill = 0;
    CpuSet(&scratch.fill, screen, control);
    actor->acceleration = 0;
    actor->velocity = 0x5000;
    actor->jitter = 0;
}

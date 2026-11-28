#include "effects/screen/orbit_background.h"
#include "engine/video/render.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
void *ScriptProc_Start(u16, u16);
void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, void *);
void Bg_SetPriority(u32, u32);

void OrbitBackground_LoadResource(struct OrbitBackground *p)
{
    u32 layers[1];
    p->resource = ScriptProc_Start(0xC091, 0xB12);
    layers[0] = 0;
    Bg_SetupLayers(3, 2, p->resource, 0, 0, 1, layers);
    Bg_SetPriority(1, 1);
    if (OrbitBackground_IsSpecialMode()) {
        Bg_DisableDisplay(DISPCNT_BG1_ON);
        p->specialMode = 1;
    } else {
        if (p->enabled != 0) {
            Bg_EnableDisplay(DISPCNT_BG1_ON);
        } else {
            Bg_DisableDisplay(DISPCNT_BG1_ON);
        }
        p->specialMode = 0;
    }
}

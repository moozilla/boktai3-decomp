#include "global.h"
#include "engine/engine.h"
#include "ui/pause/scene_hud_display.h"

void Hud_SetupBackgroundLayer(struct SceneHudState *, u32, s32, s32, u32);
void Hud_InitializePanelTransition(struct SceneHudState *);
void Hud_InitializeThreeIcons(struct SceneHudState *);

/* Resources keyed 0x92B3 carry their map data 0x1B4 bytes in. */
static inline u32 Resource_MapData(void *r)
{
    return (u32)r + 0x1B4;
}
void sub_08167FC0(struct SceneHudState *p)
{
    p->panelResource = (u32)ScriptProc_Start(0xC091, 0xA597);
    p->resource1C = (u32)ScriptProc_Start(0xC091, 0xDB77);
    p->largePanelResource = (u32)ScriptProc_Start(0xC091, 0xCE05);
    p->panelConfig = Resource_MapData(ScriptProc_Start(0x92B3, 0xEFDA));
    p->config30 = Resource_MapData(ScriptProc_Start(0x92B3, 0x771E));
    p->config30 = Resource_MapData(ScriptProc_Start(0x92B3, 0x500));
    p->config34 = Resource_MapData(ScriptProc_Start(0x92B3, 0x2E9));
    p->largePanelConfig = Resource_MapData(ScriptProc_Start(0x92B3, 0x6458));
    if (p->controlMode == 8)
        Hud_SetupBackgroundLayer(p, p->largePanelResource, 0, 0, p->largePanelConfig);
    else
        Hud_SetupBackgroundLayer(p, p->panelResource, 0, 0, p->panelConfig);
    p->timedStatusIconVisible = 0;
    p->panelInitialized = 0;
    p->messageDisplayTimer = 0;
    Hud_InitializePanelTransition(p);
    Hud_InitializeThreeIcons(p);
}

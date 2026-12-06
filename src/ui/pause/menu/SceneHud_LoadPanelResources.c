#include "global.h"
#include "engine/engine.h"
#include "engine/video/palette_resource.h"
#include "ui/pause/scene_hud_display.h"
// starts the HUD panel resources and configs then sets up the background layer (large panel in control mode 8) and initializes panel transition and icon

void Hud_SetupBackgroundLayer(struct SceneHudState *, void *, s32, s32, const u16 *);
void Hud_InitializePanelTransition(struct SceneHudState *);
void Hud_InitializeThreeIcons(struct SceneHudState *);

/* Resources keyed 0x92B3 carry their panel colors in bank 13. */
static inline const u16 *Resource_MapData(struct PaletteResource *resource)
{
    return resource->banks[13];
}
void SceneHud_LoadPanelResources(struct SceneHudState *p)
{
    p->panelResource = ScriptProc_Start(0xC091, 0xA597);
    p->resource1C = ScriptProc_Start(0xC091, 0xDB77);
    p->largePanelResource = ScriptProc_Start(0xC091, 0xCE05);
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

#include "global.h"
#include "engine/video/palette_resource.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "engine/input.h"
struct Blob {
    u32 words[8];
};
struct LinkMenu {
    u8 task[0x18];
    u8 state, entered, pad1a[2];
    u32 timer;
    int window;
    void *background;
    void *script;
    void *resource;
    struct Blob blob;
    u8 draw50[8];
    u32 flags;
    u8 pad5c[0x54];
};
void TextWindowManager_DestroyAllWindows(void);
void PaletteLevels_Reset(void);
void SpriteOam_ResetQueue(int);
void Video_OnFrameNoOp(void);
void Video_OnRenderNoOp(void);
void sub_0821969C(void);
void Video_SetRenderCallbacks(int, void *, void *, void *);
void Hud_SetMode(int);
void Bg_ClearTilemap(int);
void *ScriptProc_Start(int, int);
void Bg_SetupLayers(int, int, void *, int, int, int, void *);
void BgGfx_LoadTilemapSimple(int, int, int, int, int);
void Wireless_RequestDisconnectMode(void);
void Sound_FadeOutChannel10(int);
void WirelessStatusMenu_InitDisplay(struct LinkMenu *);
void WirelessResultPanel_InitBackground(struct LinkMenu *, int);
int TextWindow_Create(int, int, int, int);
void TextWindow_SetScript(int, void *);
void TextWindow_Refresh(int, int);
void TextWindow_StartPlayback(int);
void TextWindow_Destroy(int);
void Sound_PlaySong(int);
int Wireless_GetStatus(void);
int Callback_InvokeActor(void *, void *);
extern void *gWirelessStatusMenuStateHandlers[];
void Anim_Remove(void *);
void WirelessResultPanel_InitBackground(struct LinkMenu *p, int layer)
{
    void *resource = ScriptProc_Start(0xC091, 0xCF15);
    struct PaletteResource *palette;
    p->resource = resource;
    Bg_SetupLayers(1, 0, resource, 0, 0, 1, &layer);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    palette = ScriptProc_Start(0x92B3, 0x26BB);
    CpuSet(palette->banks, gBgPaletteBuffer, 256);
}
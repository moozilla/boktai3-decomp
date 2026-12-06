#include "global.h"
#include "engine/video/render.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "gba/io_reg.h"
#include "engine/video/render.h"
#include "bosses/vanargand/screen_palette_transition_layout.h"
void Bg_SetupLayers(int, int, void *, int, int, int, void *);
u8 *BgGfx_LoadMapCached(u16);
void ScreenPalette_ProjectPosition(s32, void *, s32, s32);

void Vanargand_InitBackgroundAttachment(struct VanargandPairAttack *owner,
                                        struct ScreenPaletteTransition *part, void *coordinates)
{
    s32 layer;
    void *resource = BgGfx_LoadMapCached(0xa96a);
    part->resource = resource;
    layer = 2;
    Bg_SetupLayers(3, 0, resource, 0, 0, 1, &layer);
    part->coordinates = coordinates;
    ZeroFill8(part->offset);
    part->timer = 0;
    part->enabled = 0;
    part->state = 0;
    Bg_DisableDisplay(DISPCNT_BG1_ON);
    part->palettes = owner->fadeA;
    ScreenPalette_ProjectPosition(1, part->coordinates, 136, -70);
}

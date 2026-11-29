#include "effects/screen/background_flash.h"
#include "engine/video/palette_resource.h"
#include "engine/video/render.h"
void BackgroundFlash_LoadPalette(void)
{
    CpuSet(((struct PaletteResource *)ScriptProc_Start(0x92B3, 0xE39B))->banks[12],
           gBgPaletteBank12, 0x04000008);
}

#include "global.h"
#include "engine/video/render.h"
#include "bosses/vanargand/screen_layer_pair_layout.h"

void ScreenLayers_HidePair(struct ScreenLayerPair *screen)
{
    screen->firstFlags |= 1;
    screen->secondFlags |= 1;
    if (screen->layer) {
        Bg_DisableDisplay(1);
    } else {
        Bg_DisableDisplay(3);
    }
}

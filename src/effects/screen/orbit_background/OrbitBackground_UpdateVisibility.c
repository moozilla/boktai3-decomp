#include "effects/screen/orbit_background.h"
void OrbitBackground_UpdateVisibility(struct OrbitBackground *background)
{
    if (gEngineFlags & 0x800) {
        if (LinkSession_SelectedStatus())
            background->enabled = 0;
        else if (!background->enabled) {
            OrbitBackground_ResetOrbit(background);
            background->enabled = 1;
        }
        if (background->enabled)
            Bg_EnableDisplay(0x200);
        else
            Bg_DisableDisplay(0x200);
    } else {
        if (OrbitBackground_IsSpecialMode()) {
            if (!background->specialMode)
                background->specialMode = 1;
        } else if (background->specialMode) {
            background->specialMode = 0;
            if (background->enabled)
                OrbitBackground_ResetOrbit(background);
        }
        if (background->enabled && !background->specialMode)
            Bg_EnableDisplay(0x200);
        else
            Bg_DisableDisplay(0x200);
    }
}

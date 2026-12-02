#include "player/appearance/player_visuals.h"
#include "global.h"
#include "engine/video/render.h"
#include "player/player.h"

const void *Player_GetCollisionData(void)
{
    if (gPlayers[0] == 0)
        return gPaletteBankData + PLAYER_CAPTURE_FALLBACK_PALETTE_BANK * 16 * sizeof(u16);
    return gPlayers[0]->animation.palette;
}

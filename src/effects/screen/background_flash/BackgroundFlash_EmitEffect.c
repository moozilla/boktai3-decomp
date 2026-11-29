#include "effects/screen/background_flash.h"
#include "player/player.h"
void PlayerContact_ApplySyntheticContact(void *, void *, u32, u32, u32, u32);
void BackgroundFlash_EmitEffect(void *source)
{
    if (gPlayers[0])
        PlayerContact_ApplySyntheticContact(gPlayers[0], source, 0, 0, 0, 0x1000);
}

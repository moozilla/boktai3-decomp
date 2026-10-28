#include "background_flash.h"
extern void *gPlayers;
void PlayerContact_ApplySyntheticContact(void *, void *, u32, u32, u32, u32);
void BackgroundFlash_EmitEffect(void *source)
{
    if (gPlayers)
        PlayerContact_ApplySyntheticContact(gPlayers, source, 0, 0, 0, 0x1000);
}

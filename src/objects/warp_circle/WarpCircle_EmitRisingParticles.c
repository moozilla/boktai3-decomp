#include "objects/warp_circle/warp_circle.h"
#include "player/player.h"
void PlayerCue_Motion7Variant3(u8 *, u32, u32);
void WarpCircle_EmitRisingParticles(struct WarpCircle *actor)
{
    if (actor->frame == 16)
        PlayerCue_Motion7Variant3((u8 *)gPlayers[0], 4, 0);
    if (actor->frame <= 31 && !(actor->frame & 3))
        WarpCircle_InitRisingParticle(&actor->particles[actor->frame >> 2], &actor->world);
    actor->frame++;
    if (actor->frame > 32)
        WarpCircle_SetUpdate(actor, WarpCircle_WaitForRetraction);
}

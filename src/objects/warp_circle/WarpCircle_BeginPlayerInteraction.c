#include "objects/warp_circle/warp_circle.h"
#include "player/player.h"
void PlayerCue_Motion7Turn(u8 *, u32, u32);
s32 WarpCircle_IsTetherNearby(struct WarpCircle *);
s32 TetherActor_BeginKindFourStateNine(void);
s32 Script_Call(u32, void *);
void WarpCircle_BeginPlayerInteraction(struct WarpCircle *actor)
{
    if (actor->lift > 1)
        actor->lift -= 2;
    else
        actor->lift = 0;
    actor->sprite.position.y = actor->world.y + actor->lift;
    if (actor->lift == 0) {
        if (gPlayers[0]->tetherMode == 0) {
            PlayerCue_Motion7Turn((u8 *)gPlayers[0], 4, 0);
            actor->tetherAccepted = 0;
            if (WarpCircle_IsTetherNearby(actor)) {
                if (TetherActor_BeginKindFourStateNine())
                    actor->tetherAccepted = 1;
            }
            actor->sprite.flags &= ~0x200;
            actor->sprite.renderMode = 3;
            actor->shadow.flags |= 1;
            WarpCircle_SetUpdate(actor, WarpCircle_ExtendForScript);
            if (actor->pendingScriptId != 0)
                Script_Call(actor->pendingScriptId, 0);
        }
    }
}

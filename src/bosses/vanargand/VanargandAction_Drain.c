#include "bosses/vanargand/vanargand_pair_attack.h"
#include "player/player.h"

void VanargandAction_Drain(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p) && p->base.actionState != 17)
        Vanargand_RequestState(p, VANARGAND_STATE_DRAIN);
    if (p->base.actionFinished) {
        struct Player *player = p->base.players[0];
        u32 mask = 0x1000;
        if (!(player->statusFlags & mask)) {
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
            return;
        } else {
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RELEASE);
        }
    }
}

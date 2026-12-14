#include "bosses/vanargand/vanargand_pair_attack.h"
#include "player/player.h"

static inline u8 Vanargand_IsPlayerReadyMode(u8 mode)
{
    if (mode == 0 || mode == 2)
        return TRUE;
    return FALSE;
}

void VanargandAction_ChargeBeam(void *object)
{
    struct VanargandPairAttack *p = object;
    u32 consumed = Vanargand_ConsumeActionEntry(p);
    if (consumed) {
        ((struct VanargandPairAttack *)object)->head.backdropFade.paletteSet =
            Vanargand_IsPlayerReadyMode(p->base.players[0]->actionMode);
        Vanargand_RequestState(p, VANARGAND_STATE_CHARGE_BEAM);
    } else if (p->base.actionFinished) {
        if (((struct VanargandPairAttack *)object)->lowered == 0)
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RISE);
        else
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DESCEND);
    }
    p->base.actionTimer++;
}

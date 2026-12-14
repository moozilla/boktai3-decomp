#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void SabataScript_Charge(struct Sabata *sabata)
{
    if (Sabata_TakeStepEntry(sabata)) {
        u32 state = 0xF;
        sabata->base.actionAnimation = state;
    }
    if (sabata->base.actionFinished)
        Trigger_ConsumePending(&sabata->base.messages.queue, 1);
    sabata->base.actionTimer++;
}

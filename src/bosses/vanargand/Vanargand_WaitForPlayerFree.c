#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Vanargand_SetPendingCue(void *, u16);
void Vanargand_WaitForPlayerFree(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *actor = p;
    u32 flag = 4;
    p->base.actionFlags |= flag;
    Vanargand_SetPendingCue(p, 3);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->stage <= 2) {
            u16 delay = 6;
            p->paletteSelector = 0;
            p->paletteMode = 6;
            p->paletteShift = delay;
            p->paletteFrame = 0;
        }
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
    if (!p->base.reactionPhase && !actor->paletteMode) {
        s32 busy = Player_IsSlotInActionTwelveOrThirtyEight(0);
        if (!busy) {
            p->base.actionFinished = 1;
            p->base.reactionPhase = 1;
            p->base.reactionTimer = busy;
        }
    }
}

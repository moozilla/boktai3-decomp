#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "engine/input.h"
#include "engine/ram.h"
#include "link/wireless/random.h"
// Tentative family name: actor animation/state handlers; specific actor identity unknown.
s32 Mod(s32, s32);
void Ratatosk_UpdateDebugMoveViewer(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    if (gPadState[0].pressed & R_BUTTON) {
        if (++p->animationIndex > 36)
            p->animationIndex = 0;
        p->actionCounter = 0;
        p->base.actionAnimation = p->animationIndex;
    }
    if (gPadState[0].pressed & L_BUTTON) {
        q->duration = 128;
        q->destination = *(Mod(RANDOM_NEXT(), 9) + q->points);
        Ratatosk_EnterPhase(p, RATATOSK_ATTACK_RELOCATE);
    }
    if (p->base.actionFinished == 1 && q->base.actionState != RATATOSK_MOVE_STRETCH)
        p->base.actionAnimation = RATATOSK_MOVE_IDLE;
}

#include "global.h"
#include "objects/deck_cannons/callback_slot_layout.h"
// deck cannon recoil: pushes position 20 along the facing axis for 3 frames then enters state 3 (CallbackSlot_RestorePosition eases it back)
// confidence=low: moves 20 units along x (flag 4) or y for three frames, then switches to state 3.
void CallbackSlot_UpdateRecoilKick(struct CallbackSlot *p)
{
    if (p->flags & 4)
        p->position.x += 20;
    else
        p->position.z += 20;
    p->timer++;
    if (p->timer > 2) {
        u8 state = 3;
        p->state = state;
        p->phase = 0;
        p->timer = 0;
    }
}

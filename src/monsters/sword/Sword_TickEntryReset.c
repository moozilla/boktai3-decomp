#include "monsters/sword/phase_object.h"

void Sword_InitBobbing(struct PhaseObject *);
void Sword_UpdateTimedOscillation(struct PhaseObject *);
void Sword_WaitForPrimaryActionCompletion(struct PhaseObject *);
void Sword_TickEntryReset(struct PhaseObject *p)
{
    s32 i;
    if (!(p->frame & 7)) {
        if (++p->turnSpeed > 7)
            p->turnSpeed = 7;
    }
    for (i = 0; i < p->turnSpeed; i++) {
        if (++p->rotation == 0x80) {
            for (; i <= 3; i++) {
                p->entries[i].phase = 0x80;
                p->entries[i].flags |= 1;
            }
            p->turnSpeed = 0;
            Sword_InitBobbing(p);
            PhaseObject_EnterMode(p, 1, SWORD_MODE_BOB);
            p->update = Sword_UpdateTimedOscillation;
            p->transition = Sword_WaitForPrimaryActionCompletion;
        }
    }
}

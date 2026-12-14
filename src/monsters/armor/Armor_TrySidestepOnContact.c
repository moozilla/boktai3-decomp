#include "monsters/armor/armor_ai.h"
#include "global.h"

struct ArmorActor {
    u8 pad0[0xb32];
    u16 flags;
    u8 pad1[4];
    u8 type;
    u8 pad2[0x1126 - 0xb39];
    s16 accumulated;
};
void ActorController_SetBehavior(struct ArmorActor *, s32);

void Armor_TrySidestepOnContact(void *unused0, void *unused1, struct ArmorActor *p)
{
    struct ArmorActor *q = p;
    if (!(p->flags & ARMOR_FLAG_DEFEATED)) {
        if ((u8)(p->type - 4) <= 1) {
            if (!(p->flags & ARMOR_FLAG_ARMORED) && p->accumulated <= 0) {
                p->accumulated = 300;
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_SIDESTEP);
            }
            return;
        }
        if (p->type == 11) {
            if ((p->flags & ARMOR_FLAG_ARMORED) && q->accumulated <= 0) {
                q->accumulated = 300;
                ActorController_SetBehavior(q, ARMOR_BEHAVIOR_SIDESTEP);
            }
        }
    }
}

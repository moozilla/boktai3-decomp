#include "global.h"
#include "monsters/armor/armor_part_queue.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
struct ArmorBody {
    u8 pad0[0x5AC];
    u16 orbitX;
    u8 pad5AE[2];
    u16 orbitZ;
    u8 pad5B2[0xE];
    u8 state;
};

static inline void SetPartState(struct ArmorLaunchPart *p, u32 state)
{
    u8 active = 1;
    p->active = active;
    p->action = state;
    p->flags |= active;
}

void Armor_UpdatePartOrbit(struct ArmorLaunchPart *p)
{
    struct ArmorBody *parent = p->parent;

    p->angle += (u8)p->turnDirection;
    p->position.x = parent->orbitX + Div(gSineTable[(p->angle + 64) & 255] * 200, 4096);
    p->position.z = parent->orbitZ + Div(gSineTable[p->angle] * 200, 4096);
    if (--p->timer == 0) {
        switch (parent->state) {
            case 2:
                SetPartState(p, 2);
                break;
            case 3:
                SetPartState(p, 3);
                break;
            case 4:
                SetPartState(p, 4);
                break;
        }
    }
}

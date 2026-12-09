#include "npc/otenko/otenko_actor.h"

static u32 sOtenkoStateEntries[] = {
    0,         0x802EA09, 0x802EA4D, 0x802EA91, 0x802EBD1, 0x802EC91, 0x802EEA9,
    0x802F0C1, 0x802F111, 0x802F299, 0x802F525, 0x802F585, 0x802F761, 0x802F92D,
    0x81CEE51, 0x81CEF3D, 0x81CEFCD, 0x81CF265, 0x81CF399, 0x802FB69, 0x81CF579,
    0x81CF62D, 0x81CF84D, 0x81CF8A5, 0x81CF9E9, 0x81CFB05, 0x81CFB55, 0x81CEE19,
    0x81CF519, 0x81CF491, 0x81CF4F1, 0x81CFC45, 0x81CFCA5, 0x81CFDA5};

s32 Otenko_OnStateChange(struct OtenkoActor *p)
{
    s32 result;
    if (p->nextState >= 1 && p->nextState <= 0x22) {
        void (*callback)(void) = (void (*)(void))sOtenkoStateEntries[p->nextState];
        p->prevState = p->nextState;
        p->stateCallback = callback;
        p->stateFrame = 0;
        p->animationEntered = 1;
        p->animationPhase = 0;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

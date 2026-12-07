#include "global.h"

struct FlashingActorEffect {
    u8 unknown0[0xad2];
    u16 flashValue, flashTicks;
};
s32 ActorEffect_SelectFlashingValue(struct FlashingActorEffect *p, s32 value)
{
    s32 result;
    if (p->flashTicks == 0) {
        result = value;
    } else {
        u16 ticks = --p->flashTicks;
        if (!((ticks >> 2) & 1))
            result = value;
        else
            result = p->flashValue;
    }
    return result;
}

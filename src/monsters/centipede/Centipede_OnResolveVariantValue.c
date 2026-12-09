#include "global.h"
static const u32 sCentipedeVariantValues[] = {0x1C, 0x1F, 0x26, 0x30};
struct Q {
    u8 filler[8];
    u16 h8;
    u8 f2[4];
    u16 hE;
};
struct R {
    u8 f[4];
    u8 *p;
    u8 f2[0x2c2 - 8];
    u16 h2c2;
    u8 f3[0x2d0 - 0x2c4];
    u32 flags;
};
u32 Centipede_OnResolveVariantValue(struct R *s)
{
    struct Q *q = (struct Q *)(s->p + 0x48);
    if (q->hE == 0) {
        u32 c = 0x10000;
        s->flags |= c;
        return sCentipedeVariantValues[q->h8 & 3];
    }
    return 0;
}

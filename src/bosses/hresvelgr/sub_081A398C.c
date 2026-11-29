#include "global.h"
s16 *TetherActor_GetPosition(u8 *);
void TetherActor_RequestKindNineAction(u16, u8);

struct TetheredActor {
    u8 unknown0[0x1C];
    s16 anchorX, anchorY, anchorZ;
    u8 unknown22[0x7C - 0x22];
    u16 tetherId;
    u8 unknown7E[0x163 - 0x7E];
    u8 tetherKind;
};
bool32 sub_081A398C(struct TetheredActor *actor)
{
    s16 *pos = TetherActor_GetPosition((u8 *)actor);
    s32 dx = pos[0] - actor->anchorX;
    s32 dz = pos[2] - actor->anchorZ;
    if (dx * dx + dz * dz <= 0x3fff) {
        TetherActor_RequestKindNineAction(actor->tetherId, actor->tetherKind);
        return TRUE;
    }
    return FALSE;
}

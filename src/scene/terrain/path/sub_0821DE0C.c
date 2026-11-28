#include "global.h"
#include "scene/terrain/terrain_trap_probe.h"
void Trap_FindBySerial(u32);
void sub_0821DE0C(struct TrapProbe *probe)
{
    s32 i;
    for (i = 0; i < probe->count; i++)
        Trap_FindBySerial(probe->serials[i]);
}

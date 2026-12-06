#include "scene/terrain/terrain_trap_probe.h"
// Looks up each serial held by a trap probe with Trap_FindBySerial and discards the results; uncalled; sits beside Trap_UpdateProbeContacts
void Trap_FindBySerial(u32);
void Trap_FindProbeSerials(struct TrapProbe *probe)
{
    s32 i;
    for (i = 0; i < probe->count; i++)
        Trap_FindBySerial(probe->serials[i]);
}

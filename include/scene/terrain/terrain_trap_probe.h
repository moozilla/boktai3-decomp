#ifndef GUARD_TERRAIN_TRAP_PROBE_H
#define GUARD_TERRAIN_TRAP_PROBE_H

#include "scene/collision/contact_position.h"

/* Event codes a trap sends for a probe that entered, stayed on or left it. */
#define TRAP_EVENT_ENTER 0xDD2
#define TRAP_EVENT_STAY 0xA5BF
#define TRAP_EVENT_LEAVE 0xD5CC

struct TrapProbe {
    u16 kind;
    u8 unknown2, count;
    struct ContactPosition *position;
    u32 serials[10];
};

typedef char TrapProbeSizeCheck[sizeof(struct TrapProbe) == 0x30 ? 1 : -1];

#endif

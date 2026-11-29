#ifndef GUARD_RESOURCE_LOOKUP_H
#define GUARD_RESOURCE_LOOKUP_H
#include "global.h"
/* A sorted key -> value table searched by ResourceLookup_FindValue (binary search). */
struct ResourceLookupEntry {
    u16 key, value;
};
#endif

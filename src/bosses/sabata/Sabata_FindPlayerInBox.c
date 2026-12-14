#include "bosses/sabata/sabata.h"

static inline s32 ReadPositionReference(u32 *entry, struct ContactPosition **out)
{
    *out = (struct ContactPosition *)*entry;
    return *out != NULL;
}

/* The index of the first of COUNT tracked player positions inside the box MIN..MAX on x and z
 * (inclusive), or -1. The positions are read as raw words at 0x110 (base.playerPositions):
 * indexing the array compiles differently. */
s32 Sabata_FindPlayerInBox(struct Sabata *sabata, s32 count,
                                            struct ContactPosition *min,
                                            struct ContactPosition *max)
{
    u8 *bytes = (u8 *)sabata;
    s32 i;
    for (i = 0; i < count; i++) {
        s32 offset = i * 4;
        struct ContactPosition *pos;
        u32 address = (u32)(bytes + 0x110);

        address += offset;
        ReadPositionReference((u32 *)address, &pos);
        if (pos) {
            s32 x = pos->x;
            s32 minX = min->x;
            s32 inside = 0;
            if (x >= minX && x <= max->x && pos->z >= min->z && pos->z <= max->z)
                inside = 1;
            if (inside)
                return i;
        }
    }
    return -1;
}

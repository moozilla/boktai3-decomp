#include "bosses/sabata/sabata_position.h"

void Sabata_PickRandomPathPoint(struct Sabata *sabata, u16 *out)
{
    u16 *table = gRandomTable;
    u32 index = (gRandomIndex + 1) & 1023;
    s32 sample = table[index];
    sabata->pathId = (sample >> 8) & 3;
    gRandomIndex = (index + 1) & 1023;
    sabata->pointId = Mod(table[gRandomIndex], 5);
    Path_GetPointPositionById(out, sabata->pathId, sabata->pointId);
}

static inline s32 SabataPosition_ScaleOffset(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}

void Sabata_FindPointBesidePlayer(struct Sabata *sabata, struct ContactPosition *out)
{
    struct ContactPosition point;
    struct ContactPosition *center = sabata->base.playerPositions[0];
    u32 start = sabata->base.body.direction;
    s32 quarterTurn = 0;
    u32 mask = 255;
    u32 speed = 128;
    struct ContactPosition *coordinates = &point;
    for (; quarterTurn < 4; quarterTurn++) {
        u32 angle = (start + (quarterTurn << 6)) & mask;
        s32 x = SabataPosition_ScaleOffset(gSineTable[(angle + 64) & mask] * 128);
        coordinates->x = x;
        coordinates->y = 0;
        coordinates->z = SabataPosition_ScaleOffset(speed * (gSineTable[angle & mask]));
        coordinates->x += center->x;
        coordinates->y += center->y;
        coordinates->z += center->z;
        if (Sabata_RouteTo(sabata, &point)) {
            *out = point;
            return;
        }
    }
    *out = *center;
}

s32 Sabata_GetPaletteBank(void)
{
    return 0x34;
}

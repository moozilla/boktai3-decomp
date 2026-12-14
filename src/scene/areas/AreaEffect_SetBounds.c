#include "scene/areas/area_effect.h"
static u16 sAreaEffectRadiiA[] = {0x64, 0x64, 0x70, 0x70};
static u16 sAreaEffectRadiiB[] = {0x80, 0x64, 0x70, 0x70};
void AreaEffect_SetBounds(struct AreaEffectEntry *entry, s32 kind, struct ContactPosition *position,
                          s32 rotated)
{
    s32 xRadius, zRadius;
    u32 x;
    u32 z;
    if (rotated) {
        xRadius = sAreaEffectRadiiA[kind];
        zRadius = sAreaEffectRadiiB[kind];
    } else {
        xRadius = sAreaEffectRadiiB[kind];
        zRadius = sAreaEffectRadiiA[kind];
    }
    x = (u16)position->x;
    entry->xMin = x - xRadius;
    z = (u16)position->z;
    entry->zMin = z - zRadius;
    entry->xMax = xRadius + x;
    entry->zMax = zRadius + z;
}

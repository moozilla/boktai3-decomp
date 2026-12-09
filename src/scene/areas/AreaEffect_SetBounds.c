#include "scene/areas/area_effect.h"
static const u16 sAreaEffectRadiiA[] = {0x64, 0x64, 0x70, 0x70};
void AreaEffect_SetBounds(struct AreaEffectEntry *entry, s32 kind, struct SceneVec *position,
                          s32 rotated)
{
    s32 xRadius, zRadius;
    u32 x;
    u32 z;
    if (rotated) {
        xRadius = sAreaEffectRadiiA[kind];
        zRadius = gAreaEffectRadiiB[kind];
    } else {
        xRadius = gAreaEffectRadiiB[kind];
        zRadius = sAreaEffectRadiiA[kind];
    }
    x = (u16)position->x;
    entry->xMin = x - xRadius;
    z = (u16)position->z;
    entry->zMin = z - zRadius;
    entry->xMax = xRadius + x;
    entry->zMax = zRadius + z;
}

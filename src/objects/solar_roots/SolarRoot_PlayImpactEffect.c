#include "objects/solar_roots/solar_root.h"

void ImpactFragmentGroup_SpawnRadial(u32, u32, struct ContactPosition *, u32, u32, u32, u32, u32,
                                     u32, u32, u32, u32);

void SolarRoot_PlayImpactEffect(struct SolarRootEntry *entry)
{
    ImpactFragmentGroup_SpawnRadial(3, 4, &entry->sprite.position, 0x3c, 0x1e, 0x10, 8, 8, 0, 0x100,
                                    0x18, 0x10);
    ImpactFragmentGroup_SpawnRadial(8, 8, &entry->sprite.position, 0x3c, 0x1e, 0x16, 8, 8, 0, 0x100,
                                    0x18, 0x10);
}

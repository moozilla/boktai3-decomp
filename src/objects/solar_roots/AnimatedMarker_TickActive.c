#include "objects/solar_roots/solar_root.h"

void OrbitingParticles_Create(void *, s32, s32, s32, s32);

// confidence=low: on the first tick plays sound 0x1AA and spawns orbiting particles; after eight
// ticks starts the cooldown.
void AnimatedMarker_TickActive(struct SolarRootEntry *entry)
{
    entry->sprite.priority = 2;
    if (entry->stateTimer == 0) {
        Sound_PlaySong(0x1AA);
        OrbitingParticles_Create(&entry->sprite.position, 0x100, 0x20, 0x10, 7);
    }
    if (++entry->stateTimer <= 7)
        entry->sprite.frame = 1;
    else
        SolarRoot_BeginCooldown(entry);
}

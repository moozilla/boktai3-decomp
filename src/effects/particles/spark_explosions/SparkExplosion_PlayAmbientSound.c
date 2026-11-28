#include "effects/particles/burst_emitter.h"
#include "objects/hazards/falling_objects.h"
void SparkExplosion_PlayAmbientSound(struct BurstEmitter *emitter)
{
    if (!(gEngineFlags & 0x800) && !emitter->context) {
        if (!Mod(emitter->frame, (FallingObject_Random() & 3) + 9))
            Sound_PlaySong(0x339);
    }
}

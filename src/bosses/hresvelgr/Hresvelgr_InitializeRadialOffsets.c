#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

extern s16 gSineTable[];
static inline s32 TruncateFixed(s32 value)
{
    return value >= 0 ? value >> 12 : -(-value >> 12);
}
void Hresvelgr_InitializeRadialOffsets(struct HresvelgrTravelActor *actor)
{
    s32 i;
    s32 radius;
    actor->turn = 0;
    actor->verticalSway = 0;
    actor->savedCallback = 0;
    actor->flinchDamage = 0;
    actor->base.effectTimer = 0;
    actor->invulnerabilityTimer = 0;
    actor->sunlightCooldown = 0;
    i = 0;
    radius = 128;
    for (; i <= 3; i++) {
        struct ContactPosition *position;
        s32 angle;
        // actor + 0 * 8 first, then the field offset: as one expression
        // (&actor->shotOffsets[i], 0x338) fold moves 0x338 into the index sum. angle as a
        // multiply (not 0 << 6) has fewer references, so position outranks
        // it in register allocation.
        position = (struct ContactPosition *)(i * 8 + (u32)actor);
        position = (struct ContactPosition *)((u8 *)position + 0x338);
        angle = i * 64;
        position->x = TruncateFixed(gSineTable[(angle + 64) & 255] << 7);
        position->y = 0;
        position->z = TruncateFixed(gSineTable[angle & 255] * radius);
    }
}

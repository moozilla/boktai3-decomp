#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"
#include "engine/ram.h"

void Sound_PlaySong(u32);

static inline s32 NextRandomByte(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return *(const u8 *)&gRandomTable[gRandomIndex];
}

void ScreenPhase_DampenMotion(struct DepartureActor *actor)
{
    actor->pendingDamage = 0;
    actor->contactTimer = 30;
    actor->velocity = (actor->velocity >> 1) + (actor->velocity >> 2);
    actor->slowdownTimer = 10;
    if (NextRandomByte() > 0xC4)
        Sound_PlaySong(0x587);
    else
        Sound_PlaySong(0x13E);
}

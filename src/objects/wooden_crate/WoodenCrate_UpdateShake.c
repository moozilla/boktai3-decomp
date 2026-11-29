#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "objects/wooden_crate/wooden_crate.h"
s32 Mod(s32, s32);
void WoodenCrate_UpdateShake(struct WoodenCrate *crate)
{
    if (!crate->shakeTimer)
        crate->position = crate->origin;
    else {
        crate->position.x =
            crate->origin.x + Mod(gRandomTable[gRandomIndex = (gRandomIndex + 1) & 0x3FF], 20) - 10;
        crate->position.z =
            crate->origin.z + Mod(gRandomTable[gRandomIndex = (gRandomIndex + 1) & 0x3FF], 20) - 10;
        crate->shakeTimer--;
    }
}

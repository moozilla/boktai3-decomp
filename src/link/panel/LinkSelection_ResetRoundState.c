#include "global.h"
#include "gba/io_reg.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/areas/area_effect_link.h"
// Clears elapsed time; actor values; display slots and exchange bits; seeds gRandomIndex from the shared session seed

/* The session data's random seed. */
struct LinkSeedData {
    u8 unknown0[0x60];
    u16 seed;
};

void LinkSelection_ResetRoundState(struct AreaEffectLinkState *p)
{
    struct LinkSeedData *data = (struct LinkSeedData *)p->sessionData;
    s32 i;

    p->menuElapsed = 0;
    for (i = 0; i < 4; i++) {
        p->actorValues[i] = 0;
        gSceneSelectionDisplaySlots[i] = KEYS_MASK;
    }
    p->energyConsumed = 0;
    p->sendBit = 0;
    p->receiveBit = 0;
    gRandomIndex = data->seed & 0x3ff;
}

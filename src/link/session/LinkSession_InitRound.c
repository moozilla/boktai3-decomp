#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "link/session/link_session_state.h"
#include "gba/io_reg.h"
// resets round state: copies start value clears elapsed time per-participant counters and display slots and seeds gRandomIndex from session data
/* View of the session data block used when a link game starts. */
struct LinkStartData {
    u16 unknown0, unknown2;
    u8 unknown4[0x8C - 4];
    u16 counters[4];          /* 0x8C */
    u16 alternateCounters[4]; /* 0x94 */
    u8 unknown9C[0xF0 - 0x9C];
    u16 randomSeed; /* 0xF0 */
};
void LinkSession_InitParticipantOrder(struct AreaEffectLinkState *p);
void LinkSession_CopyParticipantSlots(struct AreaEffectLinkState *p, struct LinkStartData *data);

void LinkSession_InitRound(struct AreaEffectLinkState *p)
{
    struct LinkStartData *data = (struct LinkStartData *)p->sessionData;
    s32 i;
    data->unknown2 = data->unknown0;
    p->menuElapsed = 0;
    LinkSession_InitParticipantOrder(p);
    for (i = 0; i <= 3; i++) {
        data->counters[i] = 0;
        data->alternateCounters[i] = 0;
        p->actorValues[i] = 0;
        gSceneSelectionDisplaySlots[i] = KEYS_MASK;
    }
    p->energyConsumed = 0;
    p->sendBit = 0;
    p->receiveBit = 0;
    LinkSession_CopyParticipantSlots(p, data);
    gRandomIndex = data->randomSeed & 0x3ff;
}

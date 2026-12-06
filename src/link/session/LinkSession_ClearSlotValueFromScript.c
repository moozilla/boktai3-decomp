#include "global.h"
#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
// Script command: reads p position and t slot; clears via LinkSession_ClearFirstPlayerKind or SelectionSlots_ClearValue depending on keyword m
s32 LinkSession_ClearFirstPlayerKind(void *, s32);
void SelectionSlots_ClearValue(void *, s32);
s32 LinkSession_ClearSlotValueFromScript(void)
{
    struct ContactPosition pos;
    s32 slot;
    if (Script_SeekToKeyword('p')) {
        pos.x = Script_GetValue();
        pos.y = Script_GetValue();
        pos.z = Script_GetValue();
    } else {
        pos.x = 0;
        pos.y = 0;
        pos.z = 0;
    }
    slot = Script_GetKeywordValue('t', 4);
    if (!Script_GetKeywordValue('m', 0))
        LinkSession_ClearFirstPlayerKind(&pos, slot);
    else
        SelectionSlots_ClearValue(&pos, slot);
}
#ifndef GUARD_SCRIPT_UTILITY_H
#define GUARD_SCRIPT_UTILITY_H
#include "engine/engine.h"
#include "system/save/script_reference.h"
#include "engine/input.h"
struct ScriptUtilityArguments {
    u32 count : 16;
    u32 unused : 16;
    s32 *values;
};
s32 Script_ReadValue(const void *);
u32 Script_RunBlock(u32, struct ScriptUtilityArguments *);
/* Engine flags owned by script control and the actor pause latch. */
enum ScriptEngineFlags {
    SCRIPT_ENGINE_CONTROL_LOCK = 0x200,
    SCRIPT_ENGINE_PAUSE_LATCH = 0x800
};
enum {
    SCRIPT_CONTROL_SONG_PAUSE = 8
};

void ScriptUtility_SetControlFlag(s32);
void ScriptUtility_ClearControlFlag(void);
#endif

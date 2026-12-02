#include "global.h"
#include "engine/runtime.h"
#include "system/game_state/game_state.h"
u32 Script_GetValue(void);
s32 Script_SeekToKeyword(s32);
u8 *Script_GetPc(void);
void Script_SetEntryProcedure(s32);
s32 SceneLifecycle_LoadFromScript(void)
{
    u16 procedure = Script_GetValue();
    gSceneTransitionFlags = SCENE_TRANSITION_LOAD_SCRIPT;
    if (Script_SeekToKeyword('n') == 0 || (Script_GetPc() != 0 && Script_GetValue() == 0))
        gSceneTransitionFlags |= SCENE_TRANSITION_BACKUP_REGIONS;
    Script_SetEntryProcedure((s16)procedure);
    gGameState->unk5A4 = procedure;
    return 0;
}

#include "global.h"
#include "engine/runtime.h"
s32 SceneLifecycle_IsTransitionBlocked(void);
s32 Script_SeekToKeyword(s32);
s32 Script_RestartScene(void)
{
    if (SceneLifecycle_IsTransitionBlocked() == 0) {
        gSceneTransitionFlags = SCENE_TRANSITION_RESTART;
        if (Script_SeekToKeyword('s'))
            gSceneTransitionFlags |= SCENE_TRANSITION_BACKUP_REGIONS;
        else if (Script_SeekToKeyword('r'))
            gSceneTransitionFlags |= SCENE_TRANSITION_RESTORE_REGIONS;
    }
    return 0;
}

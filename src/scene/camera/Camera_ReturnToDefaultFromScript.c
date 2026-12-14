#include "global.h"
#include "engine/ram.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_ReturnToDefault(s32);
void Camera_ReturnToDefaultFromScript(void)
{
    if (Script_SeekToKeyword('f')) {
        s32 duration = Script_GetValue();
        Camera_ReadMoveRate(gActiveCamera);
        Camera_ReturnToDefault(duration);
    }
}

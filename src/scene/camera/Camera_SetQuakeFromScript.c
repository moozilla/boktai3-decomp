#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_SetQuake(s32 target, s32 frames, s32 mode);
/* Script command CAEE: -w target strength, -f frames (default 1), -N mode (default 0); stops
   the current camera move and starts a quake (Camera_SetQuake). Measured in proc 4412 (scene
   4408, a sliding door opening): -w 32 -f 16 ramps the shake to 32 over 16 frames, and 160
   frames later -w 32 -f 15 -N 1 ends it when that ramp completes. */
void Camera_SetQuakeFromScript(void)
{
    s32 target, frames, mode;
    if (Script_SeekToKeyword('w')) {
        target = Script_GetValue();
        if (Script_SeekToKeyword('f'))
            frames = Script_GetValue();
        else
            frames = 1;
        if (Script_SeekToKeyword('N'))
            mode = Script_GetValue();
        else
            mode = 0;
        Camera_ReadMoveRate(gActiveCamera);
        Camera_SetQuake(target, frames, mode);
    }
}

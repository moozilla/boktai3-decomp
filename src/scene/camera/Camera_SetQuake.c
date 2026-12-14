#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
void Camera_SetQuake(s32 targetStrength, s32 frames, s32 mode)
{
    if (gActiveCamera && !(gEngineFlags & 0x800)) {
        if (frames == 0 && mode == 1) {
            gActiveCamera->quakeActive = 0;
            gActiveCamera->quakeStopsAtTarget = 0;
            gActiveCamera->quakeStrength = 0;
            gActiveCamera->quakeTargetStrength = 0;
        } else {
            struct SceneCameraController *camera;
            gActiveCamera->quakeActive = 1;
            camera = gActiveCamera;
            camera->quakeTargetStrength = targetStrength;
            camera->quakeRampFrames = frames;
            if ((u16)frames == 0)
                camera->quakeStrength = camera->quakeTargetStrength;
            gActiveCamera->quakeStopsAtTarget = mode;
        }
    }
}

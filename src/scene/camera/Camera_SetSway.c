#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
void Camera_SetSway(s32 a, s32 b, s32 mode)
{
    if (gActiveCamera && !(gEngineFlags & 0x800)) {
        if (b == 0 && mode == 1) {
            ((struct SceneCameraController *)gActiveCamera)->field84 = b;
            ((struct SceneCameraController *)gActiveCamera)->field85 = b;
            ((struct SceneCameraController *)gActiveCamera)->field86 = b;
            ((struct SceneCameraController *)gActiveCamera)->field88 = b;
        } else {
            struct SceneCameraController *camera;
            ((struct SceneCameraController *)gActiveCamera)->field84 = 1;
            camera = ((struct SceneCameraController *)gActiveCamera);
            camera->field88 = a;
            camera->unknown8A = b;
            if ((u16)b == 0)
                camera->field86 = camera->field88;
            ((struct SceneCameraController *)gActiveCamera)->field85 = mode;
        }
    }
}

#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
void Camera_SetSway(s32 a, s32 b, s32 mode)
{
    if (gActiveCamera && !(gEngineFlags & 0x800)) {
        if (b == 0 && mode == 1) {
            gActiveCamera->field84 = 0;
            gActiveCamera->field85 = 0;
            gActiveCamera->field86 = 0;
            gActiveCamera->field88 = 0;
        } else {
            struct SceneCameraController *camera;
            gActiveCamera->field84 = 1;
            camera = gActiveCamera;
            camera->field88 = a;
            camera->unknown8A = b;
            if ((u16)b == 0)
                camera->field86 = camera->field88;
            gActiveCamera->field85 = mode;
        }
    }
}

#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"

void Camera_RequestShake(s32 strength)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL && !(gEngineFlags & 0x800)) {
        if (strength > camera->field7E)
            camera->field7E = strength;
    }
}

#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/ram.h"
void Camera_NotifyMoveComplete(struct SceneCameraController *);
void Camera_ReturnToDefault(s32 duration)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera) {
        camera->moving = 1;
        if (duration <= 1) {
            camera->positionMode = 0;
            Camera_NotifyMoveComplete(camera);
        } else {
            camera->positionTimer = duration;
            camera->positionMode = 5;
        }
    }
}

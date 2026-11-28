#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
void Camera_NotifyMoveComplete(struct SceneCameraController *);
void Camera_PanTo(s32 duration, struct CameraPosition *position)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera) {
        camera->position.x = position->x;
        camera->position.y = position->y;
        camera->position.z = position->z;
        camera->moving = 1;
        if (duration <= 1) {
            camera->positionMode = 1;
            Camera_NotifyMoveComplete(camera);
        } else {
            camera->positionTimer = duration;
            camera->positionMode = 2;
        }
    }
}

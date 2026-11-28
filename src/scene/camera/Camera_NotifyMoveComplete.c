#include "scene/camera/scene_camera_controller.h"
#include "global.h"
void Camera_RunCompletionScript(struct SceneCameraController *);
void Camera_ConsumePendingMessage(struct SceneCameraController *);
void Camera_NotifyMoveComplete(struct SceneCameraController *camera)
{
    if (camera->completionMode == 1)
        Camera_RunCompletionScript(camera);
    else if (camera->completionMode == 2)
        Camera_ConsumePendingMessage(camera);
}

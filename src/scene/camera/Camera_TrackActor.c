#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
s32 SceneBody_GetById(u32);
void Camera_NotifyMoveComplete(struct SceneCameraController *);
void Camera_TrackActor(u32 id, struct CameraPosition *offset)
{
    if (gActiveCamera) {
        gActiveCamera->targetId = id;
        if (SceneBody_GetById(gActiveCamera->targetId)) {
            struct SceneCameraController *camera = gActiveCamera;
            camera->moving = 1;
            camera->offset = *offset;
            camera->positionMode = 3;
        }
    }
}

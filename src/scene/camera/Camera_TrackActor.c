#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
#include "scene/camera/scene_camera_vector_layout.h"
s32 SceneBody_GetById(u32);
void Camera_NotifyMoveComplete(struct SceneCameraController *);
void Camera_TrackActor(u32 id, struct SceneCameraVector *offset)
{
    if (gActiveCamera) {
        ((struct SceneCameraController *)gActiveCamera)->targetId = id;
        if (SceneBody_GetById(((struct SceneCameraController *)gActiveCamera)->targetId)) {
            struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
            camera->moving = 1;
            *(struct SceneCameraVector *)&camera->offsetX = *offset;
            camera->positionMode = 3;
        }
    }
}

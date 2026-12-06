#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "engine/video/render.h"
// Clears completionMode then calls Camera_PanToActor
void Camera_PanToActor(u32, s32, struct CameraPosition *);

void Camera_PanToActorWithoutCompletion(u32 id, s32 duration, struct CameraPosition *offset)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_PanToActor(id, duration, offset);
    }
}

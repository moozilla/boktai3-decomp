#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "engine/video/render.h"
void Camera_PanToActor(u32, s32, struct CameraPosition *);

void sub_08226454(u32 id, s32 duration, struct CameraPosition *offset)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_PanToActor(id, duration, offset);
    }
}

#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
void Camera_PanToActor(u32, s32, struct SceneCameraVector *);

void sub_08226454(u32 id, s32 duration, struct SceneCameraVector *offset)
{
    struct SceneCameraController *camera = (void *)gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_PanToActor(id, duration, offset);
    }
}

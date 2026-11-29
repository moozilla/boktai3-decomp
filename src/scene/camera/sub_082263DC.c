#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
void Camera_TrackActor(u32, struct SceneCameraVector *);

void sub_082263DC(u32 id, struct SceneCameraVector *offset)
{
    struct SceneCameraController *camera = (void *)gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_TrackActor(id, offset);
    }
}

#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "engine/video/render.h"
// Clears completionMode then calls Camera_TrackActor
void Camera_TrackActor(u32, struct CameraPosition *);

void Camera_TrackActorWithoutCompletion(u32 id, struct CameraPosition *offset)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_TrackActor(id, offset);
    }
}

#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/engine.h"

void Camera_DispatchCommands(struct SceneCameraController *);
void Camera_UpdateSecondaryTarget(struct SceneCameraController *);
void Camera_UpdatePositionMode(struct SceneCameraController *);
void Camera_UpdateShake(struct SceneCameraController *);
void Camera_ApplyPositionBounds(struct SceneCameraController *, struct CameraPosition *);

static inline s32 Scale(s32 v)
{
    s32 t = v * 3;
    s32 r;
    if (t >= 0)
        r = t >> 5;
    else
        r = -((-t) >> 5);
    return r;
}

u32 Camera_Update(struct SceneCameraController *c)
{
    u16 *out;
    struct CameraPosition *position;
    s32 x, z, ground, height;

    if (!(gEngineFlags & 0x800)) {
        Camera_DispatchCommands(c);
    }
    if (!(gEnginePauseFlags & 4)) {
        Camera_UpdateSecondaryTarget(c);
        if (c->moving == 0) {
            gCamera.position.x = c->saved.x;
            gCamera.position.y = c->saved.y;
            gCamera.position.z = c->saved.z;
        } else {
            Camera_UpdatePositionMode(c);
        }
        Camera_UpdateShake(c);
        Camera_ApplyPositionBounds(c, &gCamera.position);
    }
    out = gCameraOrigin;
    position = &gCamera.position;
    x = position->x;
    z = position->z;
    out[0] = Scale(x - z);
    ground = Scale(x + z);
    height = Scale(position->y);
    out[1] = ground - height;
    out[2] = ground + height;
    return 0;
}

#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
#include "engine/ram.h"

struct Vec {
    s16 x, y, z;
};

static inline int project(int input)
{
    int v = input * 3;
    return v >= 0 ? v >> 5 : -(-v >> 5);
}

static inline void updateScroll(void)
{
    struct Vec *out = &gCameraOrigin;
    struct CameraPosition *in = &gCamera.position;
    int xy, height, x = in->x, z = in->z;
    out->x = project(x - z);
    xy = project(x + z);
    height = project(in->y);
    out->y = xy - height;
    out->z = xy + height;
}

/* Camera setup: start at the player's saved position (raised by 150), register
   as the kind 6 (camera) cutscene receiver and become gActiveCamera. */
s32 Camera_Initialize(struct SceneCameraController *camera, u32 id)
{
    struct GameState *state;

    camera->id = id;
    camera->moving = 0;
    camera->secondaryMode = 0;
    state = gGameState;
    camera->saved.x = state->positionX;
    camera->saved.y = state->positionY + 0x96;
    camera->saved.z = state->positionZ;
    camera->boundsMode = 0;
    gCamera.position.x = camera->saved.x;
    gCamera.position.y = camera->saved.y;
    gCamera.position.z = camera->saved.z;
    updateScroll();
    camera->quakeActive = 0;
    camera->quakeStopsAtTarget = 0;
    camera->quakeStrength = 0;
    camera->quakeTargetStrength = 0;
    camera->shakeStrength = 0;
    camera->shakeOffsetX = 0;
    camera->shakeOffsetZ = 0;
    camera->rate = 0;
    updateScroll();
    if (!(gEngineFlags & 0x800))
        SceneMessages_RegisterReceiver(&camera->receiver, camera->id, 6);
    gActiveCamera = camera;
    return 0;
}

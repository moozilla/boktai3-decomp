#ifndef GUARD_SCENE_CAMERA_CONTROLLER_H
#define GUARD_SCENE_CAMERA_CONTROLLER_H

#include "engine/task.h"
#include "engine/video/render.h"
#include "script/demo_manager.h"

/* Task allocated at 082275D8. Both position paths share the scene offsets. */
struct SceneCameraController {
    struct Task task;
    u32 id;
    u16 moving, completionMode;
    struct SceneMessageReceiver receiver;
    u16 secondaryMode, secondaryTimer;
    struct CameraPosition saved, target;
    u16 positionMode, positionTimer;
    struct CameraPosition position;
    struct CameraPosition offset;
    u16 targetId;
    /* This frame's shake: Camera_RequestShake raises shakeStrength, Camera_UpdateShake turns
     * it into a random XZ offset of up to +-strength/2 and clears it. */
    u16 shakeStrength, shakeOffsetX, shakeOffsetZ;
    /* A sustained shake (Camera_SetQuake, camera command 4): quakeStrength moves toward
     * quakeTargetStrength over quakeRampFrames and feeds shakeStrength every frame; with
     * quakeStopsAtTarget it ends when the ramp does. */
    u8 quakeActive, quakeStopsAtTarget;
    u16 quakeStrength, quakeTargetStrength, quakeRampFrames;
    u16 boundsMode;
    /* X and Z in centered mode, difference and sum in diagonal mode. */
    s16 minBounds[2], maxBounds[2];
    u16 rateIsValue;
    s32 rate;
    struct CameraPosition *source;
    u32 *enabled;
};

typedef char SceneCameraControllerSizeCheck[sizeof(struct SceneCameraController) == 0xA4 ? 1 : -1];

#endif

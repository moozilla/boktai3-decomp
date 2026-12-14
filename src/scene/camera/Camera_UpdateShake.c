#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

s32 Div(s32, s32);
s32 DivArmMod(s32, s32);
void Camera_NotifyMoveComplete(struct SceneCameraController *);

u32 Camera_UpdateShake(struct SceneCameraController *camera)
{
    if (camera->quakeActive) {
        if (camera->quakeRampFrames) {
            camera->quakeStrength =
                Div(camera->quakeStrength * camera->quakeRampFrames + camera->quakeTargetStrength, camera->quakeRampFrames + 1);
            camera->shakeStrength = camera->quakeStrength;
            camera->quakeRampFrames--;
            if (camera->quakeRampFrames == 0) {
                if (camera->quakeStopsAtTarget) {
                    camera->quakeActive = 0;
                    camera->quakeStopsAtTarget = 0;
                    camera->quakeStrength = 0;
                    camera->quakeTargetStrength = 0;
                } else
                    camera->quakeStrength = camera->quakeTargetStrength;
                Camera_NotifyMoveComplete(camera);
            }
        } else
            camera->shakeStrength = camera->quakeStrength;
    }
    if (camera->shakeStrength) {
        camera->shakeOffsetX =
            DivArmMod(camera->shakeStrength, ParticleRandom_ReadDirectSample(gRandomTable)) -
            (camera->shakeStrength >> 1);
        camera->shakeOffsetZ =
            DivArmMod(camera->shakeStrength, ParticleRandom_ReadDirectSample(gRandomTable)) -
            (camera->shakeStrength >> 1);
        gCamera.position.x += camera->shakeOffsetX;
        gCamera.position.z += camera->shakeOffsetZ;
        camera->shakeStrength = 0;
    } else {
        camera->shakeOffsetX = 0;
        camera->shakeOffsetZ = 0;
    }
}

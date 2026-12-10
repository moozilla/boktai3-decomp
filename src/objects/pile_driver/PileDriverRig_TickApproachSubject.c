#include "objects/pile_driver/pile_driver_rig.h"

static inline s32 scale12(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

static inline s32 scale24(s32 value)
{
    return value >= 0 ? value >> 24 : -((-value) >> 24);
}

// Turns the rig toward the selected subject's angle and eases its distance,
// then places it on that circle with a small sway; arriving plays a sound and
// moves on to state 5.
void PileDriverRig_TickApproachSubject(struct PileDriverRig *rig)
{
    s32 targetDistance;
    s32 targetAngle;
    s32 difference;
    s32 distanceDifference;
    u32 angle;
    s32 value, wave;
    s32 x, z;

    if (rig->selectedSubject == 0) {
        targetAngle = 1920;
        targetDistance = 480;
    } else if (rig->selectedSubject == 1) {
        targetAngle = 3968;
        targetDistance = 400;
    } else if (rig->selectedSubject == 2) {
        targetAngle = 3200;
        targetDistance = 480;
    } else {
        targetAngle = 1152;
        targetDistance = 400;
    }
    {
        s32 wrapped = rig->angle - 4096;
        difference = (targetAngle - wrapped) & 4095;
        if (difference <= 2047) {
            if (difference <= 47)
                rig->angle = targetAngle;
            else
                rig->angle = (rig->angle + 48) & 4095;
        } else {
            if (difference > 4048)
                rig->angle = targetAngle;
            else
                rig->angle = (rig->angle + 4048) & 4095;
        }
    }
    angle = rig->angle >> 4;
    distanceDifference = targetDistance - rig->distance;
    rig->distance = (rig->distance * 7 + targetDistance) >> 3;
    x = scale12(rig->distance * gSineTable[(angle + 64) & 255]);
    wave = gSineTable[(rig->motionFlag + 64) & 255];
    value = (gSineTable[(angle + 64) & 255] << 5) * wave;
    if (value >= 0)
        wave = value >> 24;
    else
        wave = -((-value) >> 24);
    rig->position.x = rig->origin.x + x + wave;
    value = rig->distance * gSineTable[angle & 255];
    z = scale12(value);
    wave = gSineTable[(rig->motionFlag + 64) & 255];
    value = (gSineTable[angle & 255] << 5) * wave;
    rig->position.z = rig->origin.z + z + scale24(value);
    if (difference == 0) {
        s32 absolute = distanceDifference;
        if (absolute < 0)
            absolute = -absolute;
        if (absolute <= 31) {
            Sound_PlaySong(244);
            PileDriverRig_SetState(rig, 5);
        }
    }
}

#include "ui/pause/scene_hud_display.h"
#include "engine/math/monster_particle_random.h"
#include "engine/ram.h"

extern s16 gSineTable[];
s32 Mod(s32, s32);

static inline s32 Halve(s32 value)
{
    return value >= 0 ? value >> 1 : -(-value >> 1);
}

static inline s32 Shift12(s32 value)
{
    return value >= 0 ? value >> 12 : -(-value >> 12);
}

static inline void SceneHud_RandomizeActionIconSpin(u16 *spin)
{
    s32 speed = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + 5;
    *spin = speed;
    if (ParticleRandom_ReadDirectSample(gRandomTable) & 1)
        *spin = -speed;
}

/* Return -1 in flight, or the landed face (0 or 1) once the icon stops. */
s32 SceneHud_UpdateBouncingActionIcon(void *owner)
{
    struct SceneHudState *hud = owner;
    struct SceneHudWidgetMotion *motion = &hud->widgetMotions[0];
    struct ContactPosition *position = &motion->from;
    struct ContactPosition *velocity = &motion->to;
    u16 *angle = &motion->duration;
    u16 *spin = &motion->timer;
    s32 stopped = FALSE;
    s32 cosine;
    s32 sine;

    position->x += velocity->x;
    position->y += velocity->y;
    velocity->y++;
    if (!(++hud->actionTransferDelay & 15)) {
        if (velocity->x > 0)
            velocity->x--;
        else if (velocity->x < 0)
            velocity->x++;
    }

    if (position->x < 8) {
        position->x = 8;
        velocity->x = Halve(-velocity->x);
        SceneHud_RandomizeActionIconSpin(spin);
    } else if (position->x > 232) {
        position->x = 232;
        velocity->x = Halve(-velocity->x);
        SceneHud_RandomizeActionIconSpin(spin);
    }

    if (position->y >= 120) {
        position->y = 120;
        velocity->y = Halve(-velocity->y);
        if (velocity->y > -2) {
            velocity->x = 0;
            velocity->y = 0;
            *spin = 0;
            if ((u16)(*angle - 64) < 128)
                *angle = 128;
            else
                *angle = 0;
            stopped = TRUE;
        } else {
            SceneHud_RandomizeActionIconSpin(spin);
        }
    }

    if (stopped) {
        hud->motionWidgets[0].flags &= ~2;
        hud->motionWidgets[0].position.x = position->x - 8;
        hud->motionWidgets[0].position.y = position->y - 8;
        hud->motionWidgets[0].rotation = *angle;
        if (!hud->motionWidgets[0].rotation)
            return 0;
        Anim_LoadKeyframe(&hud->motionWidgets[0], &hud->motionResource, 206, 1);
        return 1;
    }

    *angle = (*angle + 256 + *spin) & 255;
    cosine = Shift12(-(gSineTable[(*angle + 64) & 255] * 8));
    sine = Shift12(-(gSineTable[(u8)*angle] * 8));
    hud->motionWidgets[0].flags |= 2;
    hud->motionWidgets[0].position.x = position->x + sine + cosine;
    hud->motionWidgets[0].position.y = position->y + cosine - sine;
    hud->motionWidgets[0].rotation = *angle;
    return -1;
}

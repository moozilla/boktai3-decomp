#ifndef GUARD_MOTION_SUBJECT_H
#define GUARD_MOTION_SUBJECT_H

#include "scene/collision/contact_position.h"

/*
 * A point an actor moves toward: the origin it was set from, which player it follows, and the
 * current position (the Bee's and the Bat's flight curves write their next point here).
 */
struct SceneActorMotionSubject {
    struct ContactPosition origin;
    u8 playerIndex, unknown9[3];
    struct ContactPosition position;
};

#endif // GUARD_MOTION_SUBJECT_H

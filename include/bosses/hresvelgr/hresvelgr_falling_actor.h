#ifndef GUARD_INCLUDE_BOSSES_HRESVELGR_FALLING_ACTOR_H
#define GUARD_INCLUDE_BOSSES_HRESVELGR_FALLING_ACTOR_H

#include "global.h"
#include "engine/engine.h"
#include "engine/task.h"
#include "effects/bursts/fragment_effect_sprite_layout.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "scene/collision/contact_collider.h"

/* A thrown object that falls to the ground; names are provisional. */
struct HresvelgrFallingActor {
    struct Task task;
    struct FragmentEffectSprite sprite;
    u8 animationData[0x1c];
    struct ContactCollider collider;
    struct ContactPosition origin, velocity, offset;
    struct ScaledShadow shadow;
    u16 state, stateFrame;
};

typedef char HresvelgrFallingActorSizeCheck
    [sizeof(struct HresvelgrFallingActor) == 0x13c ? 1 : -1];

#endif

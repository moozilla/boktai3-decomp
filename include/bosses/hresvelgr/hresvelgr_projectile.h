#ifndef GUARD_INCLUDE_BOSSES_HRESVELGR_PROJECTILE_H
#define GUARD_INCLUDE_BOSSES_HRESVELGR_PROJECTILE_H

#include "global.h"
#include "engine/ram.h"
#include "engine/video/anim_sprite.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "scene/collision/contact_position.h"

/* Falling projectiles; names are provisional. */
struct HresvelgrProjectile {
    struct AnimSprite sprite;
    struct ContactPosition precisePosition;
    struct ContactPosition velocity;
    struct ScaledShadow shadow;
    void (*state)(struct HresvelgrProjectile *); /* null while the slot is free */
    u16 timer;
    u16 phase;
    u16 parameter;
    u16 delay; /* frames before the projectile appears */
};

struct HresvelgrProjectilePool {
    u8 task[0x18];
    struct AnimSpriteResource resource;
    u8 unknown38[0x24];
    s16 explosionParameterA, explosionParameterB, explosionParameterC;
    u16 count;
    struct HresvelgrProjectile projectiles[16];
};

typedef char HresvelgrProjectilePoolSizeCheck
    [sizeof(struct HresvelgrProjectilePool) == 0xee4 ? 1 : -1];

#endif

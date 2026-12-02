#ifndef GUARD_SCREAMER_STATE_H
#define GUARD_SCREAMER_STATE_H

#include "engine/video/display_animation.h"
#include "engine/task.h"
#include "scene/collision/contact_swarm.h"
/* Private state begins before the end of the canonical actor record. */
struct ScreamerState {
    struct Task task;
    u32 age;
    struct ContactPosition initialPosition;
    struct ContactSwarmSprite sprite;
    struct ContactSwarmGraphics graphics;
    struct ContactCollider attackCollider, bodyCollider, frontCollider;
    u8 body[0x48];
    void *update;
    struct DisplaySequenceState sequence;
    s16 attackPower;
    s16 attackKnockback;
    s16 attackParameter;
    s16 f1CA;
    s16 f1CC;
    s16 f1CE;
    s16 f1D0;
    s16 f1D2;
    s16 f1D4;
    s16 f1D6;
    s16 facing;
    s16 f1DA;
    s16 f1DC;
    s16 f1DE;
    s16 f1E0;
    s16 f1E2;
    s16 f1E4;
    s16 f1E6;
    u16 bodyReactionFlags;
    u16 bodyRewardFlags;
    s16 f1EC;
    s16 f1EE;
    s16 f1F0;
    s16 f1F2;
    s16 f1F4;
    s16 f1F6;
    void *f1F8;
    s32 triggerRadiusSquared;
    u32 f200;
    u32 f204;
    u32 f208;
    u32 f20C;
    u32 f210;
    u32 f214;
    void *f218;
    u32 f21C;
};

typedef char ScreamerStateSizeCheck[sizeof(struct ScreamerState) == 0x220 ? 1 : -1];

#endif

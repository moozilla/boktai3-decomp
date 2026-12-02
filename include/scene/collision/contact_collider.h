#ifndef GUARD_CONTACT_COLLIDER_H
#define GUARD_CONTACT_COLLIDER_H

#include "scene/collision/contact_position.h"

/* ContactCollider.flags. */
#define CONTACT_COLLIDER_DISABLED 4 /* Takes the collider out of contact tests. */
#define CONTACT_COLLIDER_HIDDEN 8   /* Hides its contact. */

struct ContactCollider {
    struct ContactCollider *next; /* intrusive collider-manager list link */
    u16 collisionId;
    u16 flags;
    u16 unknown8;
    u16 contactFlags; /* 0xA: bit four enables player cost processing */
    struct ContactPosition position;
    struct ContactPosition offset, bounds;
    s16 x, y, z;
    u8 unknown2A[2];
    struct ContactPosition hitPoint; /* 0x2C: where a segment collider met a box */
    u32 statRewardFlags; /* 0x34: selects player hundredths gain on contact (tentative) */
    u32 reactionFlags;
    u16 unknown3C, cost;   /* 0x3C: base power, 0x3E: calculated damage */
    u16 responseParameter; /* 0x40: copied to actor response state (tentative) */
    u8 direction;
    u8 costFlags;      /* 0x43: bit three latches quarter-cost adjustment */
    u16 responseValue; /* 0x44: incoming hit-immunity duration, decremented by the defending actor */
    u8 responseFlags;  /* 0x46: edge-triggered player contact gates (tentative) */
    u8 unknown47;
    s8 damageScale; /* 0x48: signed damage multiplier in sixty-fourths */
    u8 unknown49[3];
    void (*callback)(struct ContactCollider *, struct ContactCollider *, void *);
    void *owner; /* 0x50: callback owner */
};

/* The collider's own flags (bit 2 disables it, bit 3 hides its contact, bit 8 carries a
 * direction) and the reaction flags a hit passes to the struck actor. */
static inline u32 ContactCollider_TestFlags(const struct ContactCollider *collider, u32 mask)
{
    return collider->flags & mask;
}

static inline void ContactCollider_SetFlags(struct ContactCollider *collider, u32 mask)
{
    collider->flags |= mask;
}

static inline void ContactCollider_ClearFlags(struct ContactCollider *collider, u32 mask)
{
    collider->flags &= ~mask;
}

static inline u32 ContactCollider_TestReactionFlags(const struct ContactCollider *collider,
                                                    u32 mask)
{
    return collider->reactionFlags & mask;
}

static inline void ContactCollider_SetReactionFlags(struct ContactCollider *collider, u32 mask)
{
    collider->reactionFlags |= mask;
}

static inline u32 ContactCollider_TestContactFlags(const struct ContactCollider *collider,
                                                   u32 mask)
{
    return collider->contactFlags & mask;
}

#endif

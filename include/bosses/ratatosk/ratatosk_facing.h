#ifndef GUARD_RATATOSK_FACING_H
#define GUARD_RATATOSK_FACING_H

#include "global.h"

/* Ratatosk_SetFacing (ratatosk.h) as a statement macro, for the three units where the inline
 * does not match. The do-while(0) is load-bearing, not only the macro idiom: the same body in
 * a plain block does not match Ratatosk_UpdateTurnToSavedAngle, inside do { } while (0) it
 * does. Written in a function body that loop would be a counted grouping-loop; the linter
 * does not look inside macros, so this steering is not counted (notes/review/
 * rv-boss-base_2026-12-13.md). */
#define RATATOSK_SET_FACING(actor_, heading_)                                                      \
    do {                                                                                           \
        __typeof__(actor_) facingActor = (actor_);                                                 \
        s32 shifted;                                                                               \
        u32 value;                                                                                 \
        facingActor->base.body.direction = (heading_);                                             \
        shifted = (facingActor->base.body.direction + 0x60) >> 6;                                  \
        value = 3;                                                                                 \
        value &= shifted;                                                                          \
        facingActor->base.animationFacing4 = value;                                                \
        shifted = (facingActor->base.body.direction + 0x70) >> 5;                                  \
        value = 7;                                                                                 \
        value &= shifted;                                                                          \
        facingActor->base.animationFacing8 = value;                                                \
    } while (0)

#endif

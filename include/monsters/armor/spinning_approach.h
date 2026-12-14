#ifndef GUARD_SPINNING_APPROACH_H
#define GUARD_SPINNING_APPROACH_H

#include "monsters/armor/spinning_approach_chain.h"
#include "engine/engine.h"

/* The spinning approach: a part spins up, flies at the player and returns to its group.
 * scratch holds a correction vector, then an owner-position snapshot; offset keeps the
 * initial group-relative offset; spinStep is the signed spin step. */
void SpinningApproach_InitMotion(struct ArmorLaunchPart *);
void SpinningApproach_UpdateSpinRamp(struct ArmorLaunchPart *);
void SpinningApproach_UpdateApproach(struct ArmorLaunchPart *);
void SpinningApproach_UpdateOwnerRelativeSegment(struct ArmorLaunchPart *);

#endif

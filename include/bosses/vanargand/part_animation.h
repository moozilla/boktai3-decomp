#ifndef GUARD_VANARGAND_PART_ANIMATION_H
#define GUARD_VANARGAND_PART_ANIMATION_H

#include "bosses/vanargand/vanargand_damage_part.h"
#include "engine/engine.h"

static inline void Vanargand_StartPartAnimation(struct VanargandDamagePart *part,
                                                u32 sequence, u32 flags, u32 completionAction)
{
    Anim_SetSequence(&part->sequence, (void *)part->sequenceResource, (u16)sequence, 0, (u8)flags);
    part->animation = 1;
    // Completion action 2 selects an alternate frame when the animation ends.
    part->sequenceId = completionAction;
}

#endif

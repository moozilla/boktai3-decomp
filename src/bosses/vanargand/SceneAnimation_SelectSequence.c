#include "bosses/vanargand/part_animation.h"

void SceneAnimation_SelectSequence(struct VanargandDamagePart *part, u32 sequence, u32 flags,
                                   u32 completionAction)
{
    if (sequence == 3) {
        u16 state = 7;
        part->sprite.frame = state;
        part->animation = 0;
    } else {
        Vanargand_StartPartAnimation(part, sequence, flags, completionAction);
    }
}

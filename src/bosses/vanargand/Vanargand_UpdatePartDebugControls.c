#include "global.h"
#include "bosses/vanargand/part_animation.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/input.h"
#include "gba/io_reg.h"

// confidence=low: cycles five auxiliary-animation debug modes on a key press.
void Vanargand_NudgeWorldPositionWithA(s16 *);
void Vanargand_NudgeWorldPositionWithB(s16 *);
void Vanargand_UpdatePartDebugControls(struct VanargandPairAttack *p)
{
    struct VanargandDamagePart *part = &p->part;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        VanargandPairAttack_EnterPhase(p, 0);
    }
    Vanargand_NudgeWorldPositionWithA(&part->sprite.position.x);
    Vanargand_NudgeWorldPositionWithB(&part->auxiliarySprite.sprite.position.x);
    if (gPadState[0].pressed & R_BUTTON) {
        VanargandPairAttack_EnterPhase(p, (p->base.reactionPhase + 1) % 5);
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                part->sprite.frame = 7;
                part->animation = 0;
                p->base.reactionTimer++;
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                Vanargand_StartPartAnimation(part, 0, 0, 0);
                p->base.reactionTimer++;
            }
            break;
        case 2:
            if (p->base.reactionTimer == 0) {
                Vanargand_StartPartAnimation(part, 0, 4, 0);
                p->base.reactionTimer++;
            } else {
                break;
            }
            // Fall through with a nonzero timer.
        case 3:
            if (p->base.reactionTimer == 0) {
                Vanargand_StartPartAnimation(part, 1, 0, 0);
                p->base.reactionTimer++;
            }
            break;
        case 4:
            if (p->base.reactionTimer == 0) {
                Vanargand_StartPartAnimation(part, 2, 0, 0);
                p->base.reactionTimer++;
            }
            break;
    }
}

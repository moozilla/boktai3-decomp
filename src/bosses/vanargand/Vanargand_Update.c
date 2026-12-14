#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/video/render.h"

void Vanargand_UpdateAnimationAndTargets(struct VanargandPairAttack *p);
void Vanargand_RunAction(struct VanargandPairAttack *p);
void Vanargand_EnterRequestedState(struct VanargandPairAttack *p);
void Vanargand_RunState(struct VanargandPairAttack *p);
void Vanargand_UpdatePresentation(struct VanargandPairAttack *p);

void Vanargand_Update(struct VanargandPairAttack *p)
{
    if ((gEnginePauseFlags & 7) == 0) {
        Vanargand_UpdateAnimationAndTargets(p);
        Vanargand_RunAction(p);
        Vanargand_EnterRequestedState(p);
        Vanargand_RunState(p);
        Vanargand_UpdatePresentation(p);
        p->frameCounter = ((p->frameCounter + 1) & 0xFFFF) + 1;
    }
}

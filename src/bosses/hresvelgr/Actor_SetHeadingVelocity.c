#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/contact_position_motion.h"

void Actor_SetHeadingVelocity(struct HresvelgrTravelActor *actor, s32 speed)
{
    ContactPosition_SetPolarOffset(&actor->velocity, actor->facing, speed);
}

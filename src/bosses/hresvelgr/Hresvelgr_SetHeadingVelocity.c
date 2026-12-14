#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/contact_position_motion.h"

void Hresvelgr_SetHeadingVelocity(struct HresvelgrTravelActor *actor, s32 speed)
{
    ContactPosition_SetPolarOffset(&actor->body.motion, actor->body.direction, speed);
}

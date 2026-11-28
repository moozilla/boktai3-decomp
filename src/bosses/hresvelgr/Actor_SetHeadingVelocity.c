#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/scene_vec_polar.h"

void Actor_SetHeadingVelocity(struct HresvelgrTravelActor *actor, s32 speed)
{
    SceneVec_SetPolarXZ(&actor->velocity, actor->facing, speed);
}

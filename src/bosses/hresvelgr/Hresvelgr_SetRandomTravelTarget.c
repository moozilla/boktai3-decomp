#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "engine/math/scene_vec_polar.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_SetRandomTravelTarget(struct HresvelgrTravelActor *actor)
{
    struct StateActor *state = (struct StateActor *)actor;
    s32 radius = (Random_NextSample() >> 3) % 512 + 256;
    s32 angle = Hresvelgr_RandomTravelAngle(actor);
    const struct ContactPosition *origin;

    angle &= 255;
    SceneVec_SetPolarXZ(&actor->target, angle, radius);
    origin = state->playerPositions[0];
    Hresvelgr_OffsetTravelTarget(&actor->target, origin);
    actor->target.y = 832;
}

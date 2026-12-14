#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "engine/math/scene_vec_polar.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_GetTravelTarget(struct HresvelgrTravelActor *actor, struct ContactPosition *out)
{
    struct StateActor *state = (struct StateActor *)actor;

    if (out) {
        s32 radius = (Random_NextSample() >> 3) % 512 + 256;
        s32 angle = Hresvelgr_RandomTravelAngle(actor);

        angle &= 255;
        SceneVec_SetPolarXZ(out, angle, radius);
        Hresvelgr_OffsetTravelTarget(out, state->playerPositions[0]);
        out->y = 832;
    }
}

#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/scene_vec_polar.h"

static inline void AddVector(struct ContactPosition *offset, struct ContactPosition *out)
{
    out->x += offset->x;
    out->y += offset->y;
    out->z += offset->z;
}

void Hresvelgr_UpdateAlternatingOrbit(struct HresvelgrTravelActor *actor, int tick)
{
    Hresvelgr_SetFlags(actor, 0x1c);
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        actor->side = (actor->side + 1) & 1;
    }
    if (tick > 119) {
        SceneVec_SetPolarXZ(&actor->base.body.position, (actor->side << 6) | 128, 1280);
        AddVector(actor->base.playerPositions[0], &actor->base.body.position);
        actor->base.body.position.y = actor->base.playerPositions[0]->y;
        actor->base.actionFinished = 1;
    }
}

#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/scene_vec_polar.h"

static inline void AddVector(struct SceneVec *offset, struct SceneVec *out)
{
    out->x += offset->x;
    out->y += offset->y;
    out->z += offset->z;
}

void Hresvelgr_UpdateAlternatingOrbit(struct HresvelgrTravelActor *actor, int tick)
{
    Hresvelgr_SetFlags(actor, 0x1c);
    if (actor->changed) {
        actor->changed = 0;
        actor->side = (actor->side + 1) & 1;
    }
    if (tick > 119) {
        SceneVec_SetPolarXZ(&actor->body.position, (actor->side << 6) | 128, 1280);
        AddVector(actor->origin, &actor->body.position);
        actor->body.position.y = actor->origin->y;
        actor->finished = 1;
    }
}

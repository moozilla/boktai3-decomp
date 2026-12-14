#include "global.h"
#include "scene/collision/contact_position.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
static inline void SceneMover_SetVector(struct ContactPosition *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
void Hresvelgr_SetSideTarget(struct HresvelgrTravelActor *p)
{
    struct ContactPosition *anchor = p->base.playerPositions[0];
    struct ContactPosition *other = anchor;
    if (p->side == 0) {
        SceneMover_SetVector(&p->target, 1024, 832, anchor->z);
    } else {
        SceneMover_SetVector(&p->target, other->x, 832, 1024);
    }
}

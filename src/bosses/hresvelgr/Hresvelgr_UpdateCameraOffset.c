#include "global.h"
#include "scene/collision/contact_position.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
struct ColliderActorExtent {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
void Camera_SetOffset(s32, void *);
/* Aim camera slot 8 between the player and Hresvelgr: the player's position plus the offset to
 * the boss divided by 2^shift, the shift growing with the squared distance (its high half,
 * clamped to 1-16), so a far boss pulls the camera less. */
void Hresvelgr_UpdateCameraOffset(struct HresvelgrTravelActor *actor)
{
    s32 shift = actor->base.playerDistances[0] >> 16;
    struct ContactPosition *anchor;
    struct ContactPosition delta;
    struct ColliderActorExtent offset;
    s32 value;
    struct ContactPosition *out;
    struct ContactPosition *position;
    if (shift > 15)
        shift = 16;
    else if (shift == 0)
        shift = 1;
    anchor = actor->base.playerPositions[0];
    out = &delta;
    position = &actor->base.body.position;
    delta.x = position->x - anchor->x;
    out->y = position->y - anchor->y;
    out->z = position->z - anchor->z;
    value = delta.x;
    if (value >= 0)
        value >>= shift;
    else
        value = -(-value >> shift);
    offset.x = anchor->x + value;
    value = delta.z;
    if (value >= 0)
        value >>= shift;
    else
        value = -(-value >> shift);
    offset.z = anchor->z + value;
    offset.y = anchor->y;
    Camera_SetOffset(8, &offset);
}

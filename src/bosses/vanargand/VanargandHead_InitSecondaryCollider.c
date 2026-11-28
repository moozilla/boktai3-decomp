#include "scene/collision/packed_contact_vector.h"
#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
void ScreenPhase_DampenMotion(struct DepartureActor *);
void SpatialIndex_InitEntry(void *, struct PackedContactVector *, struct PackedContactVector *,
                            struct PackedContactVector *, s32, s32, s32, s32, s32, void (*)(void),
                            void *);
void SpatialIndex_InsertEntry(void *);
void VanargandHead_InitSecondaryCollider(struct DepartureActor *actor)
{
    void *collider = &actor->primaryFlags;
    struct PackedContactVector position, size, offset;
    if (actor->motionMode != 2) {
        position.x = actor->position.x >> 12;
        position.y = actor->position.x >> 12;
        position.z = actor->position.x >> 12;
    } else {
        position = *(struct PackedContactVector *)&actor->initialPosition;
    }
    size.x = 80;
    size.y = 120;
    size.z = 55;
    offset.x = -100;
    offset.y = 60;
    offset.z = 0;
    SpatialIndex_InitEntry(collider, &position, &size, &offset, 20, 5, 1, actor->parameterA,
                           actor->parameterB, (void (*)(void))ScreenPhase_DampenMotion, actor);
    SpatialIndex_InsertEntry(collider);
}

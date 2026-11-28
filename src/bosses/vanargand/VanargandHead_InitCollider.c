#include "scene/collision/packed_contact_vector.h"
#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
void ActorReaction_MarkSequenceHit(void);
void SpatialIndex_InitEntry(void *, struct PackedContactVector *, struct PackedContactVector *,
                            struct PackedContactVector *, s32, s32, s32, s32, s32, void (*)(void),
                            void *);
void SpatialIndex_InsertEntry(void *);
void VanargandHead_InitCollider(struct DepartureActor *actor)
{
    void *collider = &actor->secondaryFlags;
    s32 category = 5;
    struct PackedContactVector position, size, offset;
    position.x = actor->position.x >> 12;
    position.y = actor->position.y >> 12;
    position.z = actor->position.z >> 12;
    size.x = 80;
    size.y = 130;
    size.z = 55;
    offset.x = -80;
    offset.y = 60;
    offset.z = 0;
    SpatialIndex_InitEntry(collider, &position, &size, &offset, 12, category, 1, actor->parameterA,
                           actor->parameterB, (void (*)(void))ActorReaction_MarkSequenceHit, actor);
    SpatialIndex_InsertEntry(collider);
    actor->secondaryFlags |= 1;
}

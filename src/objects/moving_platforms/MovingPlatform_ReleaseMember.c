#include "objects/moving_platforms/named_object.h"
#include "objects/moving_platforms/named_object_flags.h"

void MovingPlatform_ReleaseMember(struct NamedObject *object)
{
    s32 i;

    if (NamedObjectFlags_Has(0x800, &object->flags)) {
        for (i = 0; i < 4; i++) {
            if (object->cellRegistered[i]) {
                TerrainModifiers_UnregisterCell(&object->cellRegistrations[i]);
                object->cellRegistered[i] = 0;
            }
        }
        NamedObjectFlags_Remove(0x800, &object->flags);
    }
}

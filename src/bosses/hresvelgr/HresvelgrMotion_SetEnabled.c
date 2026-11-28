#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

void HresvelgrMotion_UpdatePosition(struct MotionEntry *);

static inline void Difference(struct ContactPosition *out, struct ContactPosition *a,
                              struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void HresvelgrMotion_SetEnabled(void *object, u32 enabled)
{
    struct ContactPosition previous;

    if (object) {
        struct MotionEntry *entry = object;

        if (!entry->mode && enabled == 1) {
            struct ContactPosition *old = &previous;
            struct ContactPosition *position = &entry->position;

            *old = *position;
            HresvelgrMotion_UpdatePosition(entry);
            Difference(&entry->delta, position, old);
        }
        entry->mode = enabled;
    }
}

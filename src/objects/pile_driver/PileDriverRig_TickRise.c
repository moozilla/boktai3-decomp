#include "objects/pile_driver/pile_driver_rig.h"

enum HoverResult { HOVER_UNAVAILABLE = -1, HOVER_PENDING = 0, HOVER_STARTED = 1 };

static inline enum HoverResult PileDriverRig_TryHover(struct PileDriverRig *rig,
                                                      struct PileDriver *parent, u16 frame)
{
    if (frame >= 16) {
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0) {
            PileDriverRig_SetState(rig, 2);
            return HOVER_STARTED;
        }
        return HOVER_UNAVAILABLE;
    }
    return HOVER_PENDING;
}

void PileDriverRig_TickRise(struct PileDriverRig *rig)
{
    struct PileDriver *parent = rig->parent;
    u16 *counter;
    u32 frame;
    enum HoverResult result;

    rig->colliderHold = 16;
    rig->position = rig->origin;
    counter = &rig->stateFrame;
    frame = *counter + 1;
    *counter = frame;

    result = PileDriverRig_TryHover(rig, parent, frame);
    if (result < 0)
        PileDriverRig_BeginWandering(rig);
    if (result == HOVER_PENDING) {
        if ((u16)frame >= 8)
            rig->position.y += 256 - (*counter - 8) * 16;
        else
            rig->position.y += (*counter + 1) * 32;
    }
}

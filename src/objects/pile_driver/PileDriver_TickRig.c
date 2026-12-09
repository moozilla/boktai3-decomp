#include "objects/pile_driver/pile_driver_rig.h"
#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriverRig_TickHidden(struct PileDriverRig *);
void PileDriverRig_TickRise(struct PileDriverRig *);
void PileDriverRig_TickHoverSelection(struct PileDriverRig *);
void PileDriverRig_TickWandering(struct PileDriverRig *);
void PileDriverRig_TickApproachSubject(struct PileDriverRig *);
void PileDriverRig_TickSubjectAction(struct PileDriverRig *);
void PileDriverRig_TickReturn(struct PileDriverRig *);
void PileDriverRig_TickKnockback(struct PileDriverRig *);
void PileDriverRig_TickContactPause(struct PileDriverRig *);
void PileDriverRig_TickHideBurst(struct PileDriverRig *);
static void (*const sPileDriverRigStateHandlers[])(struct PileDriverRig *) = {
    PileDriverRig_TickHidden,          PileDriverRig_TickRise,
    PileDriverRig_TickHoverSelection,  PileDriverRig_TickWandering,
    PileDriverRig_TickApproachSubject, PileDriverRig_TickSubjectAction,
    PileDriverRig_TickReturn,          PileDriverRig_TickKnockback,
    PileDriverRig_TickContactPause,    PileDriverRig_TickHideBurst,
};
void PileDriverRig_CheckContactTransition(struct PileDriverRig *);
void PileDriverRig_TickResourceDrain(struct PileDriverRig *);
void PileDriverRig_TickSprites(struct PileDriverRig *, u32);
void PileDriver_TickRig(struct PileDriver *parent)
{
    struct PileDriverRig *rig = &parent->rig;
    u32 palette;
    PileDriverRig_CheckContactTransition(rig);
    Callback_InvokeActor(rig, sPileDriverRigStateHandlers[parent->rig.state]);
    if (parent->rig.colliderHold) {
        u16 *flags = &parent->rig.collider.flags;
        u32 value = *flags;
        u32 mask = 4;
        mask |= value;
        *flags = mask;
        parent->rig.colliderHold--;
    } else {
        u16 *flags = &parent->rig.collider.flags;
        u32 value = *flags;
        u32 mask = 0xFFFB;
        mask &= value;
        *flags = mask;
        Collider_SetPosition(&parent->rig.collider, &parent->rig.position, 0);
    }
    if (!parent->skipMainSprite)
        PileDriverRig_TickResourceDrain(rig);
    palette = 91;
    {
        struct PileDriverScheduleView *schedule = (void *)parent;
        if (schedule->action) {
            if (schedule->frame >= schedule->interval)
                palette = 92;
            else if (schedule->frame >= schedule->interval - 90 && ((schedule->frame >> 2) & 1))
                palette = 92;
        }
    }
    PileDriverRig_TickSprites(rig, palette);
}

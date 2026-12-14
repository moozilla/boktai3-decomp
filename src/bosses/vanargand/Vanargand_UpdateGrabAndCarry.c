#include "bosses/vanargand/vanargand_pair_attack.h"
#include "scene/actor/motion_track.h"
#include "bosses/vanargand/paired_scene_actor.h"

// confidence=low: coordinates paired animations with an offset motion track.
void Vanargand_SetPendingCue(void *, u16);
s32 VanargandPair_FindGrabbingHalf(u8 *);
struct OrbitMotion;
s32 MotionTrack_Update(struct OrbitMotion *);
static inline u8 IsComplete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}
static inline void SetVector(struct MotionTrackVector *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline void AddReferenceOffset(const struct ContactPosition *base,
                                      struct MotionTrackVector *v)
{
    v->x = v->x + base->x;
    v->y = base->y + v->y;
    v->z = v->z + base->z;
}
void Vanargand_UpdateGrabAndCarry(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    u32 mask = 0x40;
    s32 result;
    s32 phase;
    u32 timer;
    p->base.actionFlags |= VANARGAND_FLAG_NO_DAMAGE;
    Vanargand_SetPendingCue(p, 0);
    result = p->base.actionTryUpdate(p);
    if ((s16)result > 0)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = result;
        p->base.reactionPhase = result;
        p->base.reactionTimer = result;
    }
    phase = p->base.reactionPhase;
    switch (phase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                if (!PairedSceneActor_ApplyToActiveHalf(p->pair, 13)) {
                    p->base.reactionPhase = 3;
                    p->base.reactionTimer = phase;
                }
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                u32 mask = 4;
                p->base.actionFlags |= mask;
                p->base.reactionPhase = 1;
                p->base.reactionTimer = phase;
            }
            break;

        case 1: {
            u32 mask = 4;
            p->base.actionFlags |= mask;
            timer = p->base.reactionTimer;
            if (timer == 0) {
                struct MotionTrackVector destination;
                s32 part = VanargandPair_FindGrabbingHalf((u8 *)p->pair);
                if (part == 0)
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, 14);
                else if (part == 1)
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, 14);
                else {
                    p->base.reactionPhase = 3;
                    p->base.reactionTimer = timer;
                }
                SetVector(&destination, 576, 512, 576);
                AddReferenceOffset(&p->backdrop.position, &destination);
                MotionTrack_Initialize(&p->track, &self->base.body.position, &destination, 0, 4);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair) && IsComplete(p)) {
                p->base.reactionPhase = 2;
                p->base.reactionTimer = result;
            } else {
                MotionTrack_Update((struct OrbitMotion *)&p->track);
            }
            break;
        }

        case 3:
            p->base.actionFinished = 1;
            PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 2);
            break;

        case 2:
            p->base.actionFinished = 1;
            mask = 0x20000;
            p->base.actionFlags = (p->base.actionFlags | mask) | 4;
            PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 19);
            break;
    }
}

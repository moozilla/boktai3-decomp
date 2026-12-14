#include "bosses/vanargand/capture_position.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "global.h"
#include "engine/video/display_animation.h"
#include "engine/math/scene_vec.h"
#include "player/player.h"
#include "player/cutscene/player_cue_sequence.h"
void MotionTrack_Update(void *);
static inline void SetAnimation(struct PairedSceneHalf *p, struct VanargandAttackPair *boss, u32 id,
                                u32 options)
{
    void *data = (void *)boss->effectResource;
    struct DisplaySequenceState *seq = &p->graphics.sequence;
    Anim_SetSequence(seq, data, id, (u8)p->mode, options);
    PlayerCue_StepSequenceEnded(&p->sprite, seq);
}
static inline void SetVector(struct ContactPosition *p, s32 x, s32 y, s32 z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}
static inline u8 MotionEnded(struct PairedSceneHalf *p)
{
    u8 result = 0;
    if (p->motion.active == 2)
        result = 1;
    return result;
}
void VanargandCombat_UpdatePlayerCapture(struct VanargandAttackPair *boss,
                                         struct PairedSceneHalf *p)
{
    struct ContactPosition target;
    struct ContactPosition playerTarget;
    u32 mask = 12;
    struct ContactPosition *out;
    struct ContactPosition *position;
    typeof(mask) t1;
    p->actionFlags |= mask;
    if (p->entered) {
        p->entered = 0;
        SetAnimation(p, boss, 12, 0);
        PairedSceneHalf_BeginActionPhase(p, 0);
    }
    mask = (t1 = 16);
    p->actionFlags |= t1;
    {
        u32 currentState;
        currentState = p->actionCounters[0];
        switch (currentState) {
            case 0: {
                u8 *enter;
                struct MotionTrack *motion;
                u32 entered;
                u8 *address = &p->actionEntered;
                entered = *address;
                enter = address;
                if (entered) {
                    *enter = currentState;
                    SetVector(&target, 640, 528, 640);
                    MotionTrack_Initialize(&p->motion, &p->offset, &target, 0, 4);
                }
                out = &playerTarget;
                position = (void *)&p->sprite.position;
                out->x = position->x;
                out->y = position->y - 128;
                out->z = position->z;
                if (!p->mode) {
                    if (!Vanargand_TryCapturePlayer(gPlayers[0], &playerTarget, 1, FALSE, 1))
                        goto complete;
                    motion = &p->motion;
                } else {
                    if (!Vanargand_TryCapturePlayer(gPlayers[0], &playerTarget, 0, FALSE, 2))
                        goto complete;
                    motion = &p->motion;
                }
                MotionTrack_Update(motion);
                if (MotionEnded(p)) {
                complete: {
                    u32 next = 1;
                    p->actionCounters[0] = next;
                    p->actionCounters[1] = 0;
                    *enter = next;
                }
                }
                break;
            }

            case 1:
                p->finished = currentState;
                break;
        }
    }
}

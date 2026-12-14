#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
/* Vanargand_UpdateStaggerLeap: plays animation 4 with sound 0x587, rides a motion track (origin 0x280/0x300/0x280) spawning afterimages, then plays animation 0xF and once both halves are ready applies them and finishes (provisional name) */
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Vanargand_SetPendingCue(void *, u16);
void MotionTrack_Update(void *);
void Anim_SetFrameDurationScale(void *, u32);
static inline u8 Vanargand_IsLeapTrackComplete(struct VanargandPairAttack *p)
{
    return p->track.active == 2;
}

static inline void initialize(struct MotionTrack *track, const void *data, s16 x, s16 y, s16 z,
                              const struct MotionTrackVector *target, u32 mode,
                              struct MotionTrackVector *origin)
{
    s16 *q = &origin->x;
    *q = x;
    origin->y = y;
    origin->z = z;
    MotionTrack_Initialize(track, data, origin, target, mode);
}

void Sound_PlaySong(u32);
void VanargandAfterimagePool_Spawn(void *, void *);

static inline void Vanargand_UpdateAttackStatus(struct VanargandPairAttack *p, u32 activeFlags)
{
    if (activeFlags)
        p->flags |= activeFlags;
    else
        p->finished = 1;
}

void Vanargand_UpdateStaggerLeap(struct VanargandPairAttack *p)
{
    void *animation = &p->animation;
    struct MotionTrackVector first;
    struct VanargandDamagePart *part;
    Vanargand_UpdateAttackStatus(p, 12);
    Vanargand_SetPendingCue(p, 1);
    if (p->stateEntered) {
        p->stateEntered = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->animationResource, 4, 2, 4);
        Sound_PlaySong(0x587);
        p->delay = 0x1E;
        VanargandPairAttack_EnterPhase(p, 0);
    }
    switch (p->phase) {
        case 0:
            if (p->timer == 0) {
                initialize(&p->track, &p->body.position, 0x280, 0x300, 0x280, 0, 4, &first);
                p->timer++;
            }
            MotionTrack_Update(&p->track);
            if (Vanargand_IsLeapTrackComplete(p)) {
                VanargandPairAttack_EnterPhase(p, 1);
            } else
                VanargandAfterimagePool_Spawn(p->afterimages, &p->body.position);
            break;
        case 1:
            if (p->timer == 0) {
                SceneActors_StartUnmirroredAnimation(p, animation, p->animationResource, 0xF, 2, 2);
                Anim_SetFrameDurationScale(animation, 0x80);
                p->timer++;
                part = &p->part;
                part->sprite.frame = 7;
                part->animation = 0;
                p->bobFrequency = 0;
                p->bobShift = 0;
            }
            if (p->animationFinished) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 0x19);
                VanargandPairAttack_EnterPhase(p, 2);
            }
            break;
        case 2:
            Vanargand_UpdateAttackStatus(p, 0);
            return;
    }
    Vanargand_UpdateAttackStatus(p, 1);
}

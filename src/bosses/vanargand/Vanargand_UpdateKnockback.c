#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "scene/actor/motion_track.h"

void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);
void Vanargand_SetPendingCue(void *, u16);
void MotionTrack_Update(void *);
static inline u8 MotionComplete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}

void Vanargand_UpdateKnockback(struct VanargandPairAttack *p)
{
    void *animation = &p->head.animation;
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        struct MotionTrackVector origin;
        s16 *first;
        struct MotionTrack *track;
        s32 x, y, z;
        p->base.actionChanged = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 4, 3, 4);
        x = p->base.body.position.x;
        y = p->base.body.position.y;
        z = p->base.body.position.z;
        track = &p->track;
        x -= 0x100;
        z -= 0x100;
        first = &origin.x;
        first[0] = x;
        origin.y = y;
        origin.z = z;
        MotionTrack_Initialize(track, &p->base.body.position, &origin, 0, 4);
        Sound_PlaySong(0x586);
        p->delay = 8;
    }
    MotionTrack_Update(&p->track);
    if (MotionComplete(p))
        p->base.actionFinished = 1;
    else
        VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_STAGGER | VANARGAND_FLAG_INVULNERABLE);
}

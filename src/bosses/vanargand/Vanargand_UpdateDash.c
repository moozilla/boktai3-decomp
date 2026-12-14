#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

/* The dash (no halves left): eleven loops of the wind-up animation, then a run that eases
 * toward the player (an eighth of the remaining distance each frame), at most 1024 units from
 * (640, 640), with afterimages. Measured: about 600 units in 110 frames. */
struct Vector {
    s16 x, y, z, pad;
};
extern s16 gSineTable[];
void Vanargand_SetPendingCue(void *, u16);
u8 Callback_InvokeActor(void *, void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
void MotionTrack_Update(void *);
void VanargandAfterimagePool_Spawn(void *, void *);
s32 Math_Atan2(s32, s32);
static inline s32 Scale(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -(-x >> 12);
}
static inline void SetVector(struct Vector *v, s32 x, s32 y, s32 z)
{
    s16 *component = &v->x;
    *component = x;
    v->y = y;
    v->z = z;
}
static inline void AddVectorInPlace(struct Vector *v, struct Vector *a)
{
    u16 av;
    u32 bv;
    v->x += a->x;
    av = v->y;
    bv = (u16)a->y;
    v->y = av + bv;
    v->z += a->z;
}

static inline u8 IsComplete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}
static inline void SetPolar(struct Vector *v, s32 angle, s32 radius)
{
    s32 x = Scale(gSineTable[(angle + 64) & 255] * radius);
    v->x = x;
    v->y = 0;
    v->z = Scale(gSineTable[angle & 255] * radius);
}

void Vanargand_UpdateDash(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    u32 mask = 0x48;
    u8 result;
    p->base.actionFlags |= mask;
    Vanargand_SetPendingCue(p, 1);
    result = Callback_InvokeActor(p, p->base.actionTryUpdate);
    if (result)
        return;

    if (p->base.actionChanged) {
        p->base.actionChanged = result;
        p->base.reactionPhase = result;
        p->base.reactionTimer = result;
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                SceneActors_StartUnmirroredAnimation(p, &p->head.animation, p->head.resource, 4, 1, 0);
                Sound_PlaySong(0x586);
                p->base.reactionTimer++;
            }
            if (p->base.animationCompletions > 10) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;

        case 1:
            if (p->base.reactionTimer == 0) {
                void *track = &p->track;
                struct ContactPosition *target = p->base.playerPositions[0];
                struct Vector center;
                struct Vector destination;
                s32 dx;
                s32 dz;
                SetVector(&center, 640, 768, 640);

                dx = (&center.x)[0] - target->x;
                dz = 640 - target->z;
                if (((dx * dx) + (dz * dz)) <= 0x100000) {
                    MotionTrack_Initialize(track, &p->base.body.position, target, 0, 3);
                } else {
                    SetPolar(&destination, Math_Atan2(target->x - (&center.x)[0], target->z - 640),
                             1024);
                    AddVectorInPlace(&destination, &center);
                    destination.y = target->y;
                    MotionTrack_Initialize(track, &p->base.body.position, &destination, 0, 3);
                }
                p->base.reactionTimer++;
            }
            MotionTrack_Update(&self->track);
            if (IsComplete(self)) {
                u8 next = 2;
                p->base.reactionPhase = next;
                p->base.reactionTimer = 0;
            } else {
                VanargandAfterimagePool_Spawn(self->afterimages, &p->base.body.position);
            }
            break;

        case 2:
            p->base.actionFinished = 1;
            break;
    }
}

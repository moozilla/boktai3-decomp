#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
int Math_Atan2(int, int);
extern s16 gSineTable[];
static inline int trunc12(int x)
{
    return x >= 0 ? x >> 12 : -(-x >> 12);
}
static inline void polar(struct ContactPosition *v, s32 angle, s32 radius)
{
    s32 x = trunc12(gSineTable[(angle + 64) & 255] * radius);
    v->x = x;
    v->y = 0;
    v->z = trunc12(gSineTable[angle & 255] * radius);
}

void Ratatosk_MoveShake(struct Ratatosk *p, int tick)
{
    struct SceneActorBody *body = &p->base.body;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->base.targetPosition = body->position;
        Sound_PlaySong(0x567);
    }
    Ratatosk_SetFlags(p, 0x0200000C);
    if (!(u8)Callback_InvokeActor(p, p->base.actionReset)) {
        body->position = p->base.targetPosition;
        polar(&body->motion, (tick & 3) << 6, tick << 3);
        if (tick > 31)
            p->base.actionFinished = 1;
    }
}

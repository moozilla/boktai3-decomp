#include "bosses/vanargand/vanargand_effect.h"
struct OrbitMotion;
s32 MotionTrack_Update(struct OrbitMotion *);
void Task_Kill(void *);
void VanargandEffect_UpdateLifetime(struct VanargandEffect *p)
{
    MotionTrack_Update((struct OrbitMotion *)&p->motion);
    if (--p->lifetime == 0)
        Task_Kill(p);
}

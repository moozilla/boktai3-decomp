#include "bosses/vanargand/vanargand_effect.h"
void MotionTrack_Update(void *);
void Task_Kill(void *);
void VanargandEffect_UpdateLifetime(struct VanargandEffect *p)
{
    MotionTrack_Update(&p->motion);
    if (--p->lifetime == 0)
        Task_Kill(p);
}

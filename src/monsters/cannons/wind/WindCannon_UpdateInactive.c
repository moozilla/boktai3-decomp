#include "monsters/cannons/wind_cannon.h"
u32 WindCannon_UpdateInactive(struct FanCannon *p)
{
    if (p->wind > 0)
        p->wind--;
    return 0;
}

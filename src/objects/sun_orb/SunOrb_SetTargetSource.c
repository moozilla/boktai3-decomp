#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

struct ContactPosition *Ratatosk_GetPosition(void);
struct ContactPosition *Player_GetEffectivePosition(u32);

void SunOrb_SetTargetSource(struct OrbitEffectParams *p, u32 n)
{
    p->kind = n;
    if (n == 1)
        p->targetSource = Ratatosk_GetPosition();
    else if (n == 2)
        p->targetSource = Player_GetEffectivePosition(0);
}

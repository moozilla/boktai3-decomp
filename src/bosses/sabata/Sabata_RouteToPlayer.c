#include "global.h"
// Sabata attack helper. Field meanings remain tentative.
#define Player_GetPosition Player_GetEffectivePosition
struct ContactPosition;
struct ContactPosition *Player_GetEffectivePosition(s32);
s32 Sabata_RouteTo(void *, struct ContactPosition *);
s32 Sabata_RouteToPlayer(void *volume)
{
    return Sabata_RouteTo(volume, Player_GetEffectivePosition(0));
}

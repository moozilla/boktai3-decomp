#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "engine/ram.h"
#include "link/wireless/random.h"
// picks a random one of four diagonal points 0x100 around player 0 that lies in the nav mesh and tests the path to it via Sabata_RouteTo
s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);
s32 Mod(s32, s32);
s32 Sabata_RouteTo(struct Sabata *p, struct ContactPosition *destination);
static inline void SetVec(struct ContactPosition *v, s16 x, s16 y, s16 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline struct ContactPosition *
AddVec(struct ContactPosition *dst, struct ContactPosition *a, struct ContactPosition *b)
{
    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
    dst->z = a->z + b->z;
    return dst;
}
// confidence=low: picks a random reachable corner (+-0x100 in x/z) around player 0 and paths toward it.
s32 Sabata_RouteNearPlayer(struct Sabata *sabata)
{
    struct ContactPosition candidates[4];
    struct ContactPosition base;
    s32 i, n;
    struct Sabata *self = sabata;
    base = *(struct ContactPosition *)&gPlayers[0]->position;
    SetVec(&candidates[0], 0x100, 0, 0x100);
    SetVec(&candidates[1], 0x100, 0, -0x100);
    SetVec(&candidates[2], -0x100, 0, 0x100);
    SetVec(&candidates[3], -0x100, 0, -0x100);
    ProximityVolume_TranslateBounds(&sabata->route, &sabata->base.body.position);
    n = 0;
    for (i = 0; i < 4; i++) {
        AddVec(&candidates[n], &candidates[i], &base);
        if (Nav_IsPositionInMesh(&sabata->route, &self->base.body.position, &candidates[n]) == 1)
            n++;
    }
    if (n <= 0)
        return 0;
    i = Mod(RANDOM_NEXT(), n);
    return Sabata_RouteTo(sabata, &candidates[i]);
}

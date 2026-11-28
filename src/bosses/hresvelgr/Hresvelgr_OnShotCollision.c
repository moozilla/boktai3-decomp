#include "global.h"
#include "bosses/hresvelgr/hresvelgr_shot.h"

void Hresvelgr_ReleaseShot(struct HresvelgrShot *);

void Hresvelgr_OnShotCollision(u32 a, u32 b, struct HresvelgrShot *shot)
{
    if (shot->lifetime) {
        Hresvelgr_ReleaseShot(shot);
    }
}

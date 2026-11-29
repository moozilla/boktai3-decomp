#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/ram.h"

u16 Hresvelgr_GetAnimationIdentifier(void)
{
    return gHresvelgr->attackCollider.collisionId;
}

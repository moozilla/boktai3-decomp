#include "global.h"
#include "player/player.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
struct HresvelgrAnimationPresets {
    u32 sequence[3][3];
};
static const struct HresvelgrAnimationPresets sHresvelgrPlayerAnimationPresets = {
    {{3, 4, 5}, {6, 7, 8}, {9, 0xA, 0xB}}};
void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
const void *Player_GetCollisionData(void);
/* Play sequence 3-11, chosen by the player's actionMode (0-2) and VARIANT (0-2), and copy the
 * palette Player_GetCollisionData returns into the boss's palette 15, 14 or 13 (one per
 * actionMode). */
void Hresvelgr_SelectPlayerAnimation(struct HresvelgrTravelActor *actor, u32 variant)
{
    struct HresvelgrAnimationPresets presets = sHresvelgrPlayerAnimationPresets;
    if (variant <= 2) {
        switch (actor->base.players[0]->actionMode) {
            case 0:
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                                       presets.sequence[0][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->normalPalette[15], 0x04000008);
                break;
            case 1:
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                                       presets.sequence[1][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->normalPalette[14], 0x04000008);
                break;
            case 2:
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                                       presets.sequence[2][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->normalPalette[13], 0x04000008);
                break;
        }
    }
}

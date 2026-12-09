#include "global.h"
#include "player/player.h"
struct Hresvelgr {
    u8 unknown0[0x10C];
    struct Player *player;
    u8 unknown110[0x64];
    u8 animationData[0x20];
    u8 animation[0x430];
    u8 palette2[0x20], palette1[0x20], palette0[0x20];
};
struct HresvelgrAnimationPresets {
    u32 sequence[3][3];
};
static const struct HresvelgrAnimationPresets sHresvelgrPlayerAnimationPresets = {
    {{3, 4, 5}, {6, 7, 8}, {9, 0xA, 0xB}}};
void Hresvelgr_SetAnimation(struct Hresvelgr *, void *, void *, u32, u32, u32);
const void *Player_GetCollisionData(void);
void Hresvelgr_SelectPlayerAnimation(struct Hresvelgr *actor, u32 variant)
{
    struct HresvelgrAnimationPresets presets = sHresvelgrPlayerAnimationPresets;
    if (variant <= 2) {
        switch (actor->player->actionMode) {
            case 0:
                Hresvelgr_SetAnimation(actor, actor->animation, actor->animationData,
                                       presets.sequence[0][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->palette0, 0x04000008);
                break;
            case 1:
                Hresvelgr_SetAnimation(actor, actor->animation, actor->animationData,
                                       presets.sequence[1][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->palette1, 0x04000008);
                break;
            case 2:
                Hresvelgr_SetAnimation(actor, actor->animation, actor->animationData,
                                       presets.sequence[2][variant], 2, 0);
                CpuSet(Player_GetCollisionData(), actor->palette2, 0x04000008);
                break;
        }
    }
}

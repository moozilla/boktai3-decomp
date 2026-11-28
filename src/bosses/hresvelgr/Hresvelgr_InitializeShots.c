#include "bosses/hresvelgr/hresvelgr_shot.h"

struct HresvelgrShotPool {
    u8 unknown00[0x18];
    u8 animationData[0x28];
    s16 attackA, attackB, attackC;
    u8 unknown46[2];
    struct HresvelgrShot shots[32];
};
s32 AnimData_Load(void *, u32);
void AnimData_SelectPaletteBank(void *, u32);
void Sprite_Init(void *, void *, u32);
static inline void SetPosition(struct ContactPosition *position, s32 x, s32 y, s32 z)
{
    position->x = x;
    position->y = y;
    position->z = z;
}

s32 Hresvelgr_InitializeShots(struct HresvelgrShotPool *pool)
{
    struct HresvelgrShot *shot;
    s32 i;
    AnimData_Load(pool->animationData, 0x3070);
    AnimData_SelectPaletteBank(pool->animationData, 0x2F4);
    shot = pool->shots;
    for (i = 0; i < 32; shot++, i++) {
        Sprite_Init(shot, pool->animationData, 0);
        shot->sprite.frame = 0;
        SetPosition(&shot->sprite.position, 0x708, 0x100, 0x4B0);
        shot->sprite.flags |= 1;
        shot->lifetime = 0;
        Hresvelgr_InitShotCollider(shot, pool->attackA, pool->attackB, pool->attackC);
    }
    return 0;
}

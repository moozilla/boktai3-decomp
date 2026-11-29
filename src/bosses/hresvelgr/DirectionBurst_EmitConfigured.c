#include "global.h"
#include "engine/ram.h"
#include "bosses/vanargand/vanargand_projectiles.h"
extern const s16 gUnk_086149C4[];
struct XZ {
    u32 x, z;
};
struct ShotE {
    u32 flags;
    u8 f4[0x1c - 4];
    struct XZ pos;
    u8 f24[0x80 - 0x24];
    struct ContactPosition velocity;
    u8 flag88;
    u8 angle;
    u16 param;
    u16 speed;
    u16 f8e;
};
struct ShotG {
    u8 f[0x3c];
    u32 n;
};
struct ShotE *Hresvelgr_FindInactiveShot(void);
void EffectVariant_SetProperties(struct ShotE *, u32);

void DirectionBurst_EmitConfigured(const struct XZ *origin, u32 angle, u32 speed, u32 unused3,
                                   s32 limit, u32 unused5, u32 param, u32 flag)
{
    struct ShotG *emitter = gDirectionBurstEmitter;
    struct ShotE *shot = Hresvelgr_FindInactiveShot();
    if (shot) {
        emitter->n++;
        shot->pos = *origin;
        shot->speed = speed;
        if (limit <= 0)
            flag = 0;
        MakeOffset(&shot->velocity, angle, shot->speed);
        shot->flag88 = flag;
        shot->f8e = 0;
        EffectVariant_SetProperties(shot, angle);
        shot->angle = angle;
        shot->param = param;
        shot->flags &= ~1;
    }
}

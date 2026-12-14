#include "global.h"
#include "link/wireless/wireless_knockback_actor.h"
#include "engine/math/scene_vec_polar.h"
// Hit-volume contact callback installed by WirelessObj_InitCollisionVolumes: pushes the object away from the other entry along the quantized angle and a

struct WirelessHitEntry {
    u8 unk0[0x10];
    s16 x;
    u8 unk12[2];
    s16 z;
    u8 unk16[0xA];
    s16 offsetX;
    u8 unk22[2];
    s16 offsetZ;
};
struct Vec4i {
    s32 x, y, z, w;
};
s32 Math_Atan2(s32, s32);

/* Hit-volume contact callback: pushes the object away from the other
   entry along the (32-step quantized) angle between them. */
void WirelessObj_OnHitVolumeContact(struct WirelessKnockbackActor *pArg,
                                    struct WirelessHitEntry *other)
{
    struct WirelessKnockbackActor *p = pArg;
    struct Vec4i them, self, delta;
    struct ContactPosition dir;
    int angle;
    int sx, sz, tx, tz, dx, dz;
    self.x = sx = p->posX + p->offX;
    self.z = sz = p->posZ + p->offZ;
    them.x = tx = other->x + other->offsetX;
    them.z = tz = other->z + other->offsetZ;
    delta.x = dx = sx - tx;
    delta.z = dz = sz - tz;
    angle = Math_Atan2(dx, dz);
    angle = (angle >> 5) << 5;
    SceneVec_SetPolarXZ(&dir, angle, 8);
    p->velX = dir.x << 10;
    p->velZ = dir.z << 10;
    if ((u32)(angle - 10) > 0xEC) {
        p->f5AC += 0x3000;
        p->unk5EC = 10;
    } else {
        p->f5AC -= 0x2000;
        p->unkC0 = 0;
        p->unk5EC = 15;
    }
}

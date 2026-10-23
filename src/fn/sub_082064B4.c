#include "global.h"
struct Args {
    s32 x, y, z, a, b, c, d, e;
};
struct Message {
    u32 type : 16;
    u32 reserved : 16;
    struct Args *args;
};
extern u8 *gUnk_02000710;
void Script_Call(u32, struct Message *);
void GameState_SetEventFlag(s32);
void Player_AddExperience(s32);
#define H(p, n) (*(s16 *)((p) + (n)))
#define W(p, n) (*(u32 *)((p) + (n)))
static inline s32 clamp(s32 v)
{
    if (v > 9999)
        v = 9999;
    else if (v < 0)
        v = 0;
    return v;
}
#define INC(n) H(gUnk_02000710, n) = clamp(H(gUnk_02000710, n) + 1)
void VulcanCannon_RecordDefeat(u8 *p)
{
    struct Args a;
    struct Message m;
    u32 q = W(p, 0x174);
    if (q) {
        a.x = H(p, 0x88);
        a.y = H(p, 0x8A);
        a.z = H(p, 0x8C);
        a.a = W(p, 0x164);
        a.b = W(p, 0x168);
        a.c = W(p, 0x16C);
        a.d = W(p, 0x15C);
        a.e = W(p, 0x158);
        m.type = 8;
        m.args = &a;
        Script_Call(q, &m);
    }
    GameState_SetEventFlag(35);
    if (W(p, 0x15C) & 1) {
        u16 flags;
        Player_AddExperience(H(p, 0x150));
        H(gUnk_02000710, 0x87C) =
            H(gUnk_02000710, 0x87C) < 9999 ? H(gUnk_02000710, 0x87C) + 1 : 9999;
        H(gUnk_02000710, 0x538) =
            H(gUnk_02000710, 0x538) < 9999 ? H(gUnk_02000710, 0x538) + 1 : 9999;
        flags = H(p, 0x146);
        H(gUnk_02000710, 0x566) =
            H(gUnk_02000710, 0x566) < 9999 ? H(gUnk_02000710, 0x566) + 1 : 9999;
        if (flags & 0x80) {
            INC(0x58A);
        } else if (flags & 0x100) {
            INC(0x58C);
        } else if (flags & 0x200) {
            INC(0x58E);
        } else if (flags & 0x400) {
            INC(0x590);
        } else if (flags & 0x800) {
            INC(0x592);
        }
    }
}

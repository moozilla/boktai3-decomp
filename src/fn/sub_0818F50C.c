#include "global.h"
struct EffectPosition {
    u32 a, b;
};
struct EffectPoolSlot {
    void (*f0)(void);
    void (*f1)(void);
    u8 g[0x38];
    struct EffectPosition v;
    u8 unknown48[0x20];
    u8 lifetime;
};
struct EffectPoolSlot *EffectPool_AllocateSlot(void *);
void AnimData_Load(void *, s32);
void AnimData_SelectPaletteBank(void *, s32);
void Sprite_Init(void *, void *, s32);
void Anim_RestartSequence(void *, s32, s32, s32, s32);
void ScenePanelEffect_TickSpriteLifetime(void);
void Nidhoggr_DestroySpriteEffect(void);
void EffectPool_CreateTimedEffect(u8 *p, struct EffectPosition *q)
{
    struct EffectPoolSlot *o = EffectPool_AllocateSlot(p);
    if (o != 0) {
        u8 *r = (u8 *)o + 8;
        void (*a)(void);
        void (*b)(void);
        AnimData_Load(r, 0xC7ED);
        AnimData_SelectPaletteBank(r, 0x1AA);
        Sprite_Init((u8 *)o + 0x24, r, 0);
        Anim_RestartSequence((u8 *)o + 0x50, *(s32 *)(p + 0x53AC), 6, 0, 0);
        o->v = *q;
        a = ScenePanelEffect_TickSpriteLifetime;
        b = Nidhoggr_DestroySpriteEffect;
        o->f0 = a;
        o->f1 = b;
        o->lifetime = 100;
    }
}

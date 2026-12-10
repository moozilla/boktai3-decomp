#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "scene/collision/contact_position.h"
void *ScriptProc_Start(u32, u32);
void ResourceHeader_Relocate(u8 *, void *);
void AnimSprite_InitLinked(u8 *, u8 *, u32, u32, u32, u32, u32, void *);
void Anim_SetKeyframes(u8 *, u32, u32, u32, u32);
void Vanargand_InitBackgroundAttachment(void *, u8 *, void *);
void Vanargand_InitChargeSprite(void *, u8 *, void *);
void Vanargand_OnDamage(void);
void SceneActors_SetDamageCallback(void *, void *, void (*)(void), u32);
void Vanargand_InitAnimatedAttachment(struct VanargandPairAttack *s, u8 *t)
{
    struct ContactPosition *coords = (struct ContactPosition *)(t + 0x80);
    u32 width = 0x280, height = 0x300;
    u8 *obj;
    void *p;
    coords->x = 0x280;
    coords->y = height;
    coords->z = width;
    p = ScriptProc_Start(0xCB05, 0xB3DE);
    obj = t + 0x60;
    ResourceHeader_Relocate(obj, p);
    AnimSprite_InitLinked(t, obj, 0, 0, 2, 2, 0x3C, coords);
    Anim_SetKeyframes(t, obj, 11, 1, 0);
    *(u16 *)(t + 0x3A) = 0x6F;
    *(u8 **)(t + 0x48) = (u8 *)s->palettes;
    Vanargand_InitBackgroundAttachment(s, t + 0x90, coords);
    t += 0xA8;
    Vanargand_InitChargeSprite(s, t, coords);
    SceneActors_SetDamageCallback(s, &s->damageSource, Vanargand_OnDamage, *(u16 *)s->pad590);
}

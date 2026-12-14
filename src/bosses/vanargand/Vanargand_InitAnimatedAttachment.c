#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "scene/collision/contact_position.h"
void *ScriptProc_Start(u32, u32);
void ResourceHeader_Relocate(u8 *, void *);
void AnimSprite_InitLinked(u8 *, u8 *, u32, u32, u32, u32, u32, void *);
void Anim_SetKeyframes(u8 *, u8 *, u32, u32, u32);
void Vanargand_OnDamage(void);
void SceneActors_SetDamageCallback(void *, void *, void (*)(void), u32);
/* Load the head animation, place it at head->position and set up the backdrop fade and the
 * charge sprite that hang off the same anchor. */
void Vanargand_InitAnimatedAttachment(struct VanargandPairAttack *p, struct VanargandHeadSprite *head)
{
    struct ContactPosition *anchor = &head->position;
    u32 width = 0x280, height = 0x300;
    u8 *resource;
    void *data;
    anchor->x = 0x280;
    anchor->y = height;
    anchor->z = width;
    data = ScriptProc_Start(0xCB05, 0xB3DE);
    resource = head->resource;
    ResourceHeader_Relocate(resource, data);
    AnimSprite_InitLinked((u8 *)&head->animation, resource, 0, 0, 2, 2, 0x3C, anchor);
    Anim_SetKeyframes((u8 *)&head->animation, resource, 11, 1, 0);
    head->animation.paletteBank = 0x6F;
    head->animation.palette = p->palettes[0];
    Vanargand_InitBackgroundAttachment(p, &head->backdropFade, anchor);
    Vanargand_InitChargeSprite(p, &head->chargeSprite, anchor);
    SceneActors_SetDamageCallback(p, &p->damageSource, Vanargand_OnDamage, p->damageCallbackArgument);
}

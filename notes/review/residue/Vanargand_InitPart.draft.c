#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void *ScriptProc_Start(u32, u32);
void VanargandPair_InitAuxiliarySprite(struct VanargandPairAttack *, struct VanargandPartSprite *);
void Vanargand_InitPartCollider(struct VanargandDamagePart *);
void Vanargand_OnPartTrigger(void);
void TargetRegistry_RegisterSceneActor(void *, void *, void (*)(void));

static inline void SetPosition(struct ContactPosition *position, s32 x, s32 y, s32 z)
{
    position->x = x;
    position->y = y;
    position->z = z;
}

void Vanargand_InitPart(struct VanargandPairAttack *p, struct VanargandDamagePart *part)
{
    struct SpriteRenderResource *graphics = &part->graphics;
    AnimData_Load(graphics, 0x89CA);
    Sprite_Init(&part->sprite, graphics, 0);
    part->sprite.frame = 7;
    part->sprite.priority = 3;
    graphics->paletteKey = 0x72;
    graphics->palette = p->palettes[3];
    part->sequenceResource = ScriptProc_Start(0x922E, 0x572B);
    SetPosition(&part->sprite.position, 0x33B, 0x100, 0x33B);
    VanargandPair_InitAuxiliarySprite(p, &part->auxiliarySprite);
    Vanargand_InitPartCollider(part);
    TargetRegistry_RegisterSceneActor(&part->target, &part->collider, Vanargand_OnPartTrigger);
    part->targetActive = 0;
    part->flags = 0;
    part->breaks = 0;
    part->thresholds = p->partThresholds;
    part->mode = &p->transition;
}

#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/engine.h"

void VanargandPair_InitAuxiliarySprite(struct VanargandPairAttack *, struct VanargandPartSprite *);
void Vanargand_InitPartCollider(struct VanargandDamagePart *);
s32 Vanargand_OnPartTrigger(struct ContactCollider *, s32, s32);
s32 TargetRegistry_RegisterSceneActor(struct MotionTarget *, struct ContactCollider *,
                                      s32 (*)(struct ContactCollider *, s32, s32));

void Vanargand_InitPart(struct VanargandPairAttack *boss, struct VanargandDamagePart *part)
{
    u8 *sprite = (u8 *)&part->sprite;
    u8 *graphics = (u8 *)&part->graphics;

    AnimData_Load(graphics, 0x89CA);
    Sprite_Init(sprite, graphics, 0);
    /* Frame 7 at priority 3 uses the fourth palette bank. */
    *(u16 *)(sprite + 0x10) = 7;
    sprite[7] = 3;
    *(u16 *)(graphics + 6) = 0x72;
    *(void **)(graphics + 0xC) = boss->palettes[3];
    part->sequenceResource = ScriptProc_Start(0x922E, 0x572B);
    ContactPosition_Set(&part->sprite.position, 0x33B, 0x100, 0x33B);

    VanargandPair_InitAuxiliarySprite(boss, &part->auxiliarySprite);
    Vanargand_InitPartCollider(part);
    TargetRegistry_RegisterSceneActor(&part->target, &part->collider, Vanargand_OnPartTrigger);

    part->targetActive = 0;
    part->flags = 0;
    part->breaks = 0;
    part->thresholds = boss->partThresholds;
    part->mode = &boss->transition;
}

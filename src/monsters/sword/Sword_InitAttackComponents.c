#include "engine/video/display_sequence_sprite.h"
#include "monsters/sword/sword_task.h"

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Collider_SetBodyProperties(void *, s32, s32, s32);
void Collider_SetCallback(void *, void *, void *);
s32 Collider_Refresh(void *);
static inline s32 ReadArgument(void)
{
    return Script_GetPc() ? Script_GetValue() : 0;
}
void Sword_OnChildDestroy(void);
void Sword_OnChildContact(void);

void Sword_InitAttackComponents(struct SwordTask *sword)
{
    struct ContactPackedVector size;
    struct ContactPackedVector offset;
    struct DisplaySequenceState sequence;
    s32 i;
    size.x = 100;
    size.y = 100;
    size.z = 100;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    if (Script_SeekToKeyword('c')) {
        sword->fieldD14 = ReadArgument();
        sword->bodyD16 = ReadArgument();
        sword->fieldD18 = ReadArgument();
        sword->fieldD1A = ReadArgument();
        sword->fieldD7E = ReadArgument();
        sword->bodyD1C = ReadArgument();
        sword->bodyD1E = ReadArgument();
    }
    if (Script_SeekToKeyword('C')) {
        sword->attackD20 = ReadArgument();
        sword->attackD22 = ReadArgument();
        sword->attackD24 = ReadArgument();
        sword->attackD26 = ReadArgument();
    }
    if (Script_SeekToKeyword('n'))
        sword->count = Script_GetValue();
    else
        sword->count = 4;
    Anim_SetSequence(&sequence, (void *)ScriptProc_Start(0x922E, 0x3F72), 2,
                     (u8)(sword->variant << 2), 0);
    /* Advance the same sequence once for each component. */
    for (i = 0; i < 4; i++) {
        struct SwordComponent *child = &sword->components[i];
        struct DisplaySequenceSprite *sprite = &child->sprite;
        void *graphics = &child->graphics;
        struct ContactCollider *collider;
        child->motion.fieldF0 = 0;
        child->motion.fieldF2 = 0;
        child->motion.fieldF4 = 0;
        child->motion.fieldF8 = 0;
        child->motion.fieldFA = 1;
        child->motion.fieldFC = 0;
        child->motion.entryFlags = 0;
        child->motion.field10A = 0;
        child->motion.angle = 0;
        child->motion.field12A = 0;
        child->motion.field12B = 0;
        child->motion.field126 = 0;
        child->motion.field128 = 0;
        child->motion.field168 = 0;
        AnimData_Load(graphics, 0x5291);
        Sprite_Init(child, graphics, 0);
        DisplaySequence_StepSprite(sprite, &sequence);
        sprite->flags = 3;
        AnimData_SelectPaletteBank((void *)sprite->resource, sword->paletteBank);
        child->motion.index = i;
        child->motion.active = 0;
        child->motion.phase = 0;
        child->motion.entryFlags |= 1;
        child->motion.parent = sword;
        child->motion.field180 = 20;
        child->motion.timer = 0;
        collider = &child->attack;
        Collider_Init(collider, 0, 0x2001, 0, 16, &size, &offset);
        Collider_SetCallback(collider, Sword_OnChildDestroy, child);
        Collider_Refresh(collider);
        Collider_SetAttackProperties(collider, sword->attackD20, sword->attackD22, 0x2000,
                                     sword->attackD24, sword->attackD26);
        child->attack.flags |= 4;
        collider = &child->body;
        Collider_Init(collider, 0, 0x5009, 0, 16, &size, &offset);
        Collider_SetBodyProperties(collider, sword->bodyD16, sword->bodyD1C, sword->bodyD1E);
        Collider_SetCallback(collider, Sword_OnChildContact, child);
        Collider_Refresh(collider);
        child->body.flags |= 4;
    }
}

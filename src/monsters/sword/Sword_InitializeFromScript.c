#include "monsters/sword/sword_task.h"
#include "global.h"

void Sword_InitAttackComponents(struct SwordTask *);
void Sword_InitTask(struct SwordTask *);
static inline u8 Sword_ClampKind(s32 kind)
{
    s32 value = kind;
    if (kind < 0)
        value = 0;
    else if (kind > 1)
        value = 1;
    return value;
}

s32 Sword_InitializeFromScript(struct SwordTask *sword)
{
    s32 i;
    sword->variant = Script_GetKeywordValue('t', 0);
    sword->variant = Sword_ClampKind(sword->variant);
    sword->paletteBank = 701;
    sword->animation = 402;
    Script_SeekToKeyword('a');
    i = 0;
    for (; i < 2 && Script_GetPc(); i++)
        sword->arguments[i] = Script_GetValue();

    if (Script_SeekToKeyword('e'))
        sword->valueD6C = Script_GetValue();
    if (Script_SeekToKeyword('X')) {
        sword->valueA4 = Script_GetPc() ? Script_GetValue() : 0;
        sword->field86 = Script_GetPc() ? Script_GetValue() : 0;
    }
    Sword_InitAttackComponents(sword);
    Sword_InitTask(sword);
    return sword->ticks = 0;
}

#include "monsters/sword/sword_task.h"
#include "global.h"

void Sword_InitAttackComponents(struct SwordTask *);
void Sword_InitTask(struct SwordTask *);
s32 Sword_InitializeFromScript(struct SwordTask *sword)
{
    s32 i;
    s32 kind;
    sword->variant = Script_GetKeywordValue('t', 0);
    kind = sword->variant;
    if (kind < 0)
        kind = 0;
    else if (kind > 1)
        kind = 1;
    sword->variant = kind;
    sword->paletteBank = 701;
    sword->animation = 402;
    Script_SeekToKeyword('a');
    i = 0;
    for (; i < 2 && Script_GetPc(); i++)
        sword->arguments[i] = Script_GetValue();

    if (Script_SeekToKeyword('e'))
        sword->defeatScript = Script_GetValue();
    if (Script_SeekToKeyword('X')) {
        sword->experience = Script_GetPc() ? Script_GetValue() : 0;
        sword->rewardParameter = Script_GetPc() ? Script_GetValue() : 0;
    }
    Sword_InitAttackComponents(sword);
    Sword_InitTask(sword);
    sword->ticks = 0;
    return 0;
}

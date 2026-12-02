#include "global.h"
#include "engine/engine.h"
#include "script/key_trigger.h"

s32 KeyTrigger_Init(struct KeyTrigger *t)
{
    s32 i;
    t->script1 = NULL;
    t->script2 = NULL;
    t->flags = KEY_TRIGGER_ENABLED;
    if (Script_SeekToKeyword('p'))
        t->script2 = (void *)Script_GetValue();
    if (Script_SeekToKeyword('e'))
        t->script1 = (void *)Script_GetValue();
    if (Script_SeekToKeyword('c'))
        t->keys = Script_GetValue();
    if (Script_SeekToKeyword('d'))
        t->flags &= ~KEY_TRIGGER_ENABLED;
    if (Script_SeekToKeyword('P'))
        t->flags |= KEY_TRIGGER_IGNORE_PAUSE;
    t->args.count = 0;
    t->args.values = t->args.buf;
    if (Script_SeekToKeyword('a')) {
        for (i = 0; i <= 7 && Script_GetPc(); i++)
            t->args.values[i] = Script_GetValue();
        t->args.count = i;
    }
    return 0;
}

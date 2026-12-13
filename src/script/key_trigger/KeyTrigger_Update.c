#include "script/key_trigger.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/input.h"

struct KeyTriggerMessage {
    u32 header;
    u16 *command;
};
s32 MessageQueue_GetMessagesById(u32, struct KeyTriggerMessage **);
void Script_RunBlock(void *, void *);

void KeyTrigger_Update(struct KeyTrigger *t)
{
    struct KeyTriggerMessage *m;
    s32 n = MessageQueue_GetMessagesById(t->channel, &m);
    for (; n > 0; n--, m++) {
        switch (*m->command) {
            case 0:
                t->flags &= ~KEY_TRIGGER_ENABLED;
                break;
            case 1:
                t->flags |= KEY_TRIGGER_ENABLED;
                break;
        }
    }
    if (((t->flags & KEY_TRIGGER_IGNORE_PAUSE) || !(gEnginePauseFlags & KEY_TRIGGER_PAUSE_MASK)) &&
        (t->flags & KEY_TRIGGER_ENABLED) && (gPadState[0].pressed & t->keys)) {
        if (t->script1)
            Script_RunBlock(t->script1, &t->args);
        if (t->script2)
            Script_Call(t->script2, &t->args);
    }
}

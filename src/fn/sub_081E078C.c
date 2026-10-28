#include "global.h"

#include "engine.h"
struct Msg {
    void *text;
    u8 *pc;
    s32 value;
};
extern struct Msg gScriptMessageParams;

/* Script: text from string -c (Text_LookupString) into gScriptMessageParams, with
   -d (script position) and -e (value) (tentative). */
void ScriptMessage_SetFromScript(void)
{
    u8 *pc = 0;
    if (Script_SeekToKeyword('c'))
        pc = Script_GetPc();
    gScriptMessageParams.text = Text_LookupString(Script_ParseStringRef(pc));
    if (Script_SeekToKeyword('d'))
        gScriptMessageParams.pc = Script_GetPc();
    if (Script_SeekToKeyword('e'))
        gScriptMessageParams.value = Script_GetValue();
}

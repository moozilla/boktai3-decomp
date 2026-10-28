#include "global.h"

#include "engine.h"
#include "ram.h"
struct Msg {
    void *text;
    u8 *pc;
    s32 value;
};

/* Script: text from string -c (Text_LookupString) into (*(struct Msg *)gScriptMessageParams), with
   -d (script position) and -e (value) (tentative). */
void ScriptMessage_SetFromScript(void)
{
    u8 *pc = 0;
    if (Script_SeekToKeyword('c'))
        pc = Script_GetPc();
    (*(struct Msg *)gScriptMessageParams).text = Text_LookupString(Script_ParseStringRef(pc));
    if (Script_SeekToKeyword('d'))
        (*(struct Msg *)gScriptMessageParams).pc = Script_GetPc();
    if (Script_SeekToKeyword('e'))
        (*(struct Msg *)gScriptMessageParams).value = Script_GetValue();
}

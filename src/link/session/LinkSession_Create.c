#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/areas/area_effect_link.h"
struct LinkSessionScripts {
    u8 unknown0[0x15C];
    u32 emptySelectionScript;
    u32 selectionScript;
    u32 menuEventScript;
    u8 unknown168[0xC];
    const u8 *choiceMessageScript;
    u8 *unknown178;
    const u8 *menuMessageScript;
};
/* One u16 slot written through a 16-bit bitfield (an all-ones store
   compiles to a read-or-write). */
struct Bits16 {
    u16 v : 16;
};
void Task_LinkToPriorityList(void *);
void SerialLink_Open(void);
void LinkSession_ResetTransferCounters(struct AreaEffectLinkState *);
void LinkSession_InitSessionSettings(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, s32, void (*)(void));
u8 *Script_GetTextSourcePc(void);
void Hud_SetMode(s32);
void SessionMenu_Destroy(void *);
void ScriptPanel_ConfirmSelection(void);
void LinkSession_RunSession(void);
/* Registry routine 1745: creates the singleton at gLinkSession (0x268
   bytes) from the script options; returns the existing one if there is one,
   or 0 when a required option is missing. */
struct AreaEffectLinkState *LinkSession_Create(void)
{
    struct AreaEffectLinkState *existing = gLinkSession;
    void *m;
    struct AreaEffectLinkState *p;
    struct LinkSessionScripts *scripts;
    s32 i;
    u16 *entry;
    if (existing)
        return existing;
    {
        void *t = Heap_Alloc(0x268);
        if (!t)
            return 0;
        m = t;
    }
    Memory_Clear(m, 0x268);
    p = m;
    scripts = (struct LinkSessionScripts *)p->sessionData;
    gLinkSession = p;
    Task_SetCallbacks(p, 0, SessionMenu_Destroy);
    p->taskPriority = 1;
    p->taskPersistent = 1;
    p->taskId = 0;
    Task_LinkToPriorityList(p);
    gClockSynced = 1;
    SerialLink_Open();
    p->localPlayer = -1;
    p->finished = 0;
    p->selection = entry = p->receivedWords;
    p->sendResult = -1;
    p->playerSlot = -1;
    p->selectionPage = 0;
    p->previousSelectionPage = 1;
    p->sendBit = 0;
    p->receiveBit = 0;
    p->menuTextWindow = -1;
    for (i = 0; i <= 3; i++) {
        ((struct Bits16 *)entry)->v = 0xFFFF;
        p->peerStates[i] = 0;
        entry++;
    }
    LinkSession_ResetTransferCounters(m);
    LinkSession_InitSessionSettings(m);
    LinkSession_SetState(p, 1, ScriptPanel_ConfirmSelection);
    p->shutdownState = 3;
    p->unknownD4 = Script_GetKeywordValue('U', 0);
    p->confirmScript = Script_GetKeywordValue('Y', 0);
    p->unknownBC = Script_GetKeywordValue('l', 0);
    p->readyScript = Script_GetKeywordValue('r', 0);
    p->unknownC0 = Script_GetKeywordValue('R', 0);
    scripts->selectionScript = Script_GetKeywordValue('C', 0);
    scripts->emptySelectionScript = Script_GetKeywordValue('V', 0);
    scripts->menuEventScript = Script_GetKeywordValue('T', 0);
    p->acknowledgeScript = Script_GetKeywordValue('v', 0);
    p->shutdownScript = Script_GetKeywordValue('E', 0);
    if (!Script_SeekToKeyword('s') || !(p->disconnectMessageScript = Script_GetTextSourcePc()))
        goto fail;
    if (!Script_SeekToKeyword('L') || !(scripts->choiceMessageScript = Script_GetTextSourcePc()))
        goto fail;
    if (!Script_SeekToKeyword('c') || !(scripts->unknown178 = Script_GetPc())) {
    fail:
        return 0;
    }
    if (!Script_SeekToKeyword('e') || !(scripts->menuMessageScript = Script_GetTextSourcePc()))
        goto fail;
    Hud_SetMode(7);
    p->menuCallback = LinkSession_RunSession;
    p->unavailable = 1;
}

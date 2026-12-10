#include "global.h"
#include "link/session/link_session_state.h"

u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void LinkSession_SetMenuRequest(u32);
void Script_Call(u32, void *);
void ScriptPanel_PollSelection(void);
s32 ScriptPanel_ConfirmSelection(struct AreaEffectLinkState *p)
{
    if (LinkSession_ConsumeStateEntry(p)) {
        s32 i;
        p->menuEvent = 0;
        for (i = 0; i < 4; i++)
            p->peerStates[i] = 0;
    }
    if (p->menuElapsed > 10)
        LinkSession_SetMenuRequest(3);
    if (p->menuEvent == 3) {
        Script_Call(p->confirmScript, NULL);
        LinkSession_SetState(p, 2, ScriptPanel_PollSelection);
        p->menuEvent = 0;
        return 0;
    }
    return 0;
}

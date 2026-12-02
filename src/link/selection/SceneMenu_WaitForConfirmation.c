#include "global.h"
#include "link/selection/link_selection_mode.h"
#include "scene/areas/area_effect_link.h"
u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void LinkSession_BeginShutdown(struct AreaEffectLinkState *, void (*)(void));
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void ScriptPanel_OpenTextWindow(void);
void LinkSession_WaitForCompletionFlag(void);
static inline u16 ReadInput(struct AreaEffectLinkState *p, s32 i)
{
    if (i < 0)
        return 0xFFFF;
    return p->selection[i];
}
s32 SceneMenu_WaitForConfirmation(struct AreaEffectLinkState *p)
{
    s32 completed, i;
    LinkSession_ConsumeStateEntry(p);
    completed = 0;
    for (i = 0; i < p->participantCount; i++) {
        u16 v = ReadInput(p, i);
        if (LinkSelection_IsReady(v, LINK_SELECTION_MODE_MASK) && (v & 0x3F) == LINK_SELECTION_ACK_CONFIRMATION)
            completed++;
    }
    if (completed == p->participantCount)
        LinkSession_SetState(p, 0x1B, LinkSession_WaitForCompletionFlag);
    else if (p->playerSlot == -2 || p->playerSlot == -1 || p->menuElapsed >= LINK_CONFIRMATION_TIMEOUT_FRAMES) {
        LinkSession_BeginShutdown(p, ScriptPanel_OpenTextWindow);
        return -1;
    }
    p->requestedMode = LINK_SELECTION_READY | LINK_SELECTION_ACK_CONFIRMATION;
}

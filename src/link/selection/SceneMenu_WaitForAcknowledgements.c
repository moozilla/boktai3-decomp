#include "global.h"
#include "link/selection/link_selection_mode.h"
#include "scene/areas/area_effect_link.h"
u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
s32 LinkSession_CheckSessionReady(struct AreaEffectLinkState *);
void LinkSession_BeginShutdown(struct AreaEffectLinkState *, void (*)(void));
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void ScriptPanel_OpenTextWindow(void);
void LinkSession_WaitForReadyFlag(void);
void Script_Call(u32, void *);
static inline u16 ReadInput(struct AreaEffectLinkState *p, s32 i)
{
    if (i < 0)
        return 0xFFFF;
    return p->selection[i];
}
s32 SceneMenu_WaitForAcknowledgements(struct AreaEffectLinkState *p)
{
    s32 completed, i, count;
    u32 mask;
    if (LinkSession_ConsumeStateEntry(p)) {
        if (p->acknowledgeScript)
            Script_Call(p->acknowledgeScript, 0);
        p->acknowledgeFrames = 0;
    }
    if (LinkSession_CheckSessionReady(p) < 0) {
        LinkSession_BeginShutdown(p, ScriptPanel_OpenTextWindow);
        return -1;
    }
    completed = 0;
    i = 0;
    count = p->participantCount;
    if (completed < count) {
        mask = LINK_SELECTION_MODE_MASK;
        do {
            u16 v = ReadInput(p, i);
            if (LinkSelection_IsReady(v, mask) && (v & 0x3F) == 1)
                completed++;
            i++;
        } while (i < count);
    }
    if (completed == count)
        LinkSession_SetState(p, 0x19, LinkSession_WaitForReadyFlag);
    if (p->acknowledgeActive) {
        if (p->acknowledgeFrames > 59)
            p->requestedMode = 0x1001;
        else
            p->acknowledgeFrames++;
    }
}

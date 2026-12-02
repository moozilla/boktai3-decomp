#include "global.h"
#include "gba/io_reg.h"
#include "link/selection/link_selection_mode.h"
#include "scene/areas/area_effect_link.h"
#include "engine/ram.h"

u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
s32 LinkSession_CheckSessionReady(struct AreaEffectLinkState *);
void LinkSession_SetMenuRequest(u32);
void Script_Call(u32, void *);
void LinkSession_BeginShutdown(struct AreaEffectLinkState *, void (*)(void));
void ScriptPanel_OpenTextWindow(void);
void Bg_ClearTilemap(s32);
void ScriptNotifier_CallWithValue(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void (*)(void));
void SceneSelection_WaitForSlotTransition(void);
static inline u16 GetSlot(struct AreaEffectLinkState *p, s32 i)
{
    if (i < 0)
        return -1;
    return p->selection[i];
}
s32 LinkSelection_WaitForEmptySlots(struct AreaEffectLinkState *p)
{
    u8 *extra = p->sessionData;
    s32 i;
    s32 count;
    s32 length;
    if (LinkSession_ConsumeStateEntry(p)) {
        LinkSession_SetMenuRequest(0);
        Script_Call(p->configuration.menu.emptySelectionScript, 0);
    }
    if (LinkSession_CheckSessionReady(p) < 0) {
        LinkSession_BeginShutdown(p, ScriptPanel_OpenTextWindow);
        return -1;
    }
    count = 0;
    for (i = 0, length = p->participantCount; i < length; i++) {
        u16 slot = GetSlot(p, i);
        if (LinkSelection_IsReady(slot, LINK_SELECTION_MODE_MASK) && (slot & 0xff) == LINK_SELECTION_ACK_EMPTY_SLOTS)
            count++;
    }
    if (count == length) {
        Bg_ClearTilemap(0);
        p->menuSelection = extra[0x130];
        ScriptNotifier_CallWithValue(p);
        for (i = 0; i < 4; i++)
            gSceneSelectionDisplaySlots[i] = KEYS_MASK;
        LinkSession_SetState(p, 15, SceneSelection_WaitForSlotTransition);
    } else if (p->menuEvent == 1)
        p->requestedMode = LINK_SELECTION_READY | LINK_SELECTION_ACK_EMPTY_SLOTS;
    return 0;
}

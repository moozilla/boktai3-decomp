#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "engine/input.h"
// Tentative result-menu offsets from the contiguous callback family.
struct Drawing {
    u8 bytes[0x60];
};
struct ResultMenu {
    u8 task[0x18];
    u32 timer;
    u8 state, entered;
    u8 pad1e[0x9a];
    struct Drawing draws[22];
    void *onClose, *resource;
    int windows[4];
};
struct S;
void WirelessResultPanel_ClearStateEntry(struct S *);
struct P;
void WirelessResultPanel_UpdateRollingNumbers(struct P *);
void WirelessResultPanel_UpdateOutcomeReveal(struct P *);
void WirelessResultPanel_UpdatePointsReveal(struct P *);
void WirelessResultPanel_UpdatePointsTransfer(struct ResultMenu *);
void WirelessResultPanel_UpdateDismissal(struct ResultMenu *);
static void *sWirelessResultPanelStateHandlers[] = {
    WirelessResultPanel_ClearStateEntry,      WirelessResultPanel_UpdateRollingNumbers,
    WirelessResultPanel_UpdateOutcomeReveal,  WirelessResultPanel_UpdatePointsReveal,
    WirelessResultPanel_UpdatePointsTransfer, WirelessResultPanel_UpdateDismissal,
};
void Sound_PauseChannel10(int);
void Sound_PlaySong(int);
void sub_08249238(void *);
void Task_Kill(void *);
int Wireless_GetStatus(void);
void TextWindow_Destroy(int);
void Callback_InvokeActor(void *, void *);
void Anim_Remove(void *);
void Sprite_Remove(void *);
int WirelessResultPanel_Update(struct ResultMenu *p)
{
    if (Wireless_GetStatus()) {
        int i;
        for (i = 0; i < 4; i++)
            TextWindow_Destroy(p->windows[i]);
        Task_Kill(p);
    } else
        Callback_InvokeActor(p, sWirelessResultPanelStateHandlers[p->state]);
    return 0;
}
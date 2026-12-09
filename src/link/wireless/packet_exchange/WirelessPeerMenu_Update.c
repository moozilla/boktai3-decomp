#include "global.h"
#include "link/wireless/peer_panel.h"
// Task update callback installed by WirelessPeerPanel_Create: when wireless status is clear updates connection state, runs the state callback and update
int Wireless_GetStatus(void);
static void (*sWirelessPeerMenuStateHandlers[])(struct WirelessPeerMenu *) = {
    WirelessPeerMenu_UpdateCancelInput,           WirelessPeerMenu_UpdateDismissibleNotice,
    WirelessPeerMenu_UpdatePeerConfirmation,      WirelessPeerMenu_UpdateStatusNotice,
    WirelessPeerMenu_UpdatePeerUnavailable,       WirelessPeerMenu_UpdateSearchRestartNotice,
    WirelessPeerMenu_UpdateResetAfterErrorNotice, WirelessPeerMenu_UpdateExit,
};
int WirelessPeerMenu_Update(struct WirelessPeerMenu *menu)
{
    int i;
    struct WirelessPeerPanel *panel;
    if (!Wireless_GetStatus()) {
        WirelessPeerMenu_UpdateConnectionState(menu);
        Callback_InvokeActor(menu, sWirelessPeerMenuStateHandlers[menu->state]);
        panel = menu->panels;
        for (i = 0; i < 2; i++, panel++)
            WirelessPeerPanel_Update(menu, panel, i);
    }
    return 0;
}

#include "global.h"
#include "link/wireless/peer_panel.h"
// Task update callback installed by WirelessPeerPanel_Create: when wireless status is clear updates connection state, runs the state callback and update
int Wireless_GetStatus(void);
extern const void *gWirelessPeerMenuStateHandlers[];
int WirelessPeerMenu_Update(struct WirelessPeerMenu *menu)
{
    int i;
    struct WirelessPeerPanel *panel;
    if (!Wireless_GetStatus()) {
        WirelessPeerMenu_UpdateConnectionState(menu);
        Callback_InvokeActor(menu, gWirelessPeerMenuStateHandlers[menu->state]);
        panel = menu->panels;
        for (i = 0; i < 2; i++, panel++)
            WirelessPeerPanel_Update(menu, panel, i);
    }
    return 0;
}

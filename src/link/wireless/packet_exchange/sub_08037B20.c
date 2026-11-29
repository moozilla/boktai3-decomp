#include "global.h"
#include "link/wireless/peer_panel.h"
int Wireless_GetStatus(void);
extern const void *gUnk_08605780[];
int sub_08037B20(struct WirelessPeerMenu *menu)
{
    int i;
    struct WirelessPeerPanel *panel;
    if (!Wireless_GetStatus()) {
        WirelessPeerMenu_UpdateConnectionState(menu);
        Callback_InvokeActor(menu, gUnk_08605780[menu->state]);
        panel = menu->panels;
        for (i = 0; i < 2; i++, panel++)
            WirelessPeerPanel_Update(menu, panel, i);
    }
    return 0;
}

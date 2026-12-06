#include "global.h"
#include "engine/ram.h"
#include "link/wireless/rfu_manager.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"
// Child-side RFU link manager event callback (parent search, connect, link loss/recovery, errors); counterpart of WirelessController_OnLinkEvent which h

int RfuManager_SendData(int);
int RfuManager_Stop(int);

void WirelessController_OnChildLinkEvent(u8 msg)
{
    WirelessController *p = gWirelessController;
    if (p == 0)
        return;
    switch (msg) {
        case LMAN_MSG_RECV_DATA_REQ_COMPLETED:
            RfuManager_SendData(1);
            break;
        case LMAN_MSG_INITIALIZE_COMPLETED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
            break;
        case LMAN_MSG_PARENT_FOUND:
            p->availableSlots = gRfuLinkManager.event.param[0];
            break;
        case LMAN_MSG_SEARCH_PARENT_PERIOD_EXPIRED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
            break;
        case LMAN_MSG_CONNECT_PARENT_SUCCEEDED:
            p->parentSlot = gRfuLinkManager.event.param[0];
            rfu_setRecvBuffer(TYPE_NI, p->parentSlot, &p->roster, sizeof(p->roster));
            WirelessController_SetOperation(p, WIRELESS_OP_CHILD_HANDSHAKE);
            break;
        case LMAN_MSG_CONNECT_PARENT_FAILED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
            break;
        case LMAN_MSG_CHILD_NAME_SEND_COMPLETED: {
            s32 n;
            p->discoveredPeerCount = 0;
            n = gRfuLinkStatus->connSlotFlag;
            while (--n != 0)
                p->discoveredPeerCount++;
            break;
        }
        case LMAN_MSG_CHILD_NAME_SEND_FAILED_AND_DISCONNECTED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
            break;
        case LMAN_MSG_LINK_LOSS_DETECTED_AND_START_RECOVERY:
            p->selectedSlots |= gRfuLinkManager.event.param[0];
            p->timer = p->operation;
            WirelessController_SetOperation(p, WIRELESS_OP_SECOND_HANDSHAKE_WAIT);
            break;
        case LMAN_MSG_LINK_RECOVERY_SUCCEEDED:
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            WirelessController_SetOperation(p, p->timer);
            break;
        case LMAN_MSG_LINK_LOSS_DETECTED_AND_DISCONNECTED:
        case LMAN_MSG_LINK_RECOVERY_FAILED_AND_DISCONNECTED:
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (p->operation > 0xf) {
                WirelessController_SetOperation(p, WIRELESS_OP_HANDLE_SEND_ERROR);
                RfuManager_Stop(1);
            } else {
                WirelessController_SetOperation(p, WIRELESS_OP_SEARCH_RESTART_DELAY);
            }
            break;
        case LMAN_MSG_LINK_DISCONNECTED_BY_USER:
            WirelessController_SetOperation(p, WIRELESS_OP_SEARCH_RESTART_DELAY);
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            break;
        case LMAN_MSG_RFU_POWER_DOWN:
            WirelessController_SetOperation(p, WIRELESS_OP_RESET_CONTROLLER);
            break;
        case LMAN_MSG_MANAGER_STOPPED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
            break;
        case LMAN_MSG_MANAGER_FORCED_STOPPED_AND_RFU_RESET:
            WirelessController_SetOperation(p, WIRELESS_OP_REQUEST_ADAPTER_STOP);
            break;
        case LMAN_MSG_RECOVERY_NOTICE:
            break;
        case LMAN_MSG_REQ_API_ERROR:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR) {
                RfuManager_Stop(1);
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            }
            break;
        case LMAN_MSG_WATCH_DOG_TIMER_ERROR:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR) {
                RfuManager_Stop(1);
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            }
            break;
        case LMAN_MSG_RFU_FATAL_ERROR:
            if (p->operation == WIRELESS_OP_RESET_AFTER_ERROR ||
                p->operation <= WIRELESS_OP_INIT_LINK_CALLBACKS)
                break;
        case LMAN_MSG_CLOCK_SLAVE_MS_CHANGE_ERROR_BY_DMA:
            RfuManager_Stop(1);
            WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            break;
    }
}

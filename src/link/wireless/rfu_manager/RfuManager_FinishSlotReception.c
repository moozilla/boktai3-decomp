#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
void RfuManager_NotifyEvent(u32, u32);
void RfuManager_FinishSlotReception(void)
{
    struct RfuLinkManager *s = &gRfuLinkManager;
    if (s->state == LMAN_STATE_SEND_CHILD_NAME) {
        struct RfuSlotStatusNI **slots = gRfuSlotStatusNI;
        u8 i = s->child_slot;
        if (slots[i]->send.state == SLOT_STATE_SEND_SUCCESS) {
            s->next_state = LMAN_STATE_READY;
            s->state = LMAN_STATE_READY;
            rfu_clearSlot(TYPE_NI_SEND, i);
            s->nameAcceptTimer.active &= ~(1 << s->child_slot);
            s->nameAcceptTimer.count[s->child_slot] = 0;
            RfuManager_NotifyEvent(LMAN_MSG_CHILD_NAME_SEND_COMPLETED, 0);
        }
    }
}

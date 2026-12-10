#include "global.h"
#include "link/handshake/slot_monitor.h"
// Slot monitor poll callback: exchanges search/ready words with peers; counts matches; finishes on two ready peers; restarts serial after repeated error

s32 Serial_ReceivePacket(void *);
s32 SerialLink_QueueSendWord(u32);
void SerialLink_StartTransferIfIdle(void);
void Serial_StopCommunication(void);

void LinkHandshake_UpdateSearch(struct SlotMonitor *obj)
{
    s32 i;
    s32 count = 0;
    s32 matches = 0;
    s32 ready = 0;
    s32 contiguous = TRUE;

    obj->receiveResult = Serial_ReceivePacket(obj->slots);
    obj->sendResult = SerialLink_QueueSendWord(obj->sendWord);
    if (!obj->finished && obj->role == 0)
        SerialLink_StartTransferIfIdle();
    if (SlotMonitor_CheckTimeout(obj)) {
        obj->succeeded = FALSE;
        obj->finished = TRUE;
        obj->canceled = 0;
        return;
    }
    if (obj->receiveResult >= 0) {
        obj->packetsReceived++;
        for (i = 0; i < 4; i++) {
            if (obj->slots[i] != HANDSHAKE_NO_WORD) {
                if (contiguous) {
                    if (obj->slots[i] == (HANDSHAKE_SEARCH | obj->config)) {
                        matches++;
                    } else if ((obj->slots[i] & HANDSHAKE_COMMAND_MASK) == HANDSHAKE_READY) {
                        obj->mode = obj->slots[0] & HANDSHAKE_VALUE_MASK;
                        if (obj->mode) {
                            matches++;
                            ready++;
                        }
                    }
                }
                count++;
            } else {
                contiguous = FALSE;
            }
        }
        if (count == 2 && matches == 2) {
            obj->readyFrames++;
            if (obj->readyFrames >= obj->limit)
                obj->sendWord = HANDSHAKE_READY | obj->mode;
            obj->elapsed = 0;
        } else {
            if (LinkHandshake_AdvanceTimeout(obj))
                obj->finished = TRUE;
            obj->readyFrames = 0;
        }
        if (ready == 2) {
            obj->succeeded = TRUE;
            obj->finished = TRUE;
        }
        obj->errorFrames = 0;
    } else {
        obj->sendWord = HANDSHAKE_SEARCH | obj->config;
        if (obj->receiveResult == -3) {
            obj->emptyReceivePolls++;
            if (obj->errorFrames > 29) {
                Serial_StopCommunication();
                obj->callback = LinkHandshake_UpdateRestartState;
                obj->restartPending = TRUE;
                return;
            }
            obj->errorFrames++;
            if (LinkHandshake_AdvanceTimeout(obj))
                obj->finished = TRUE;
        } else {
            obj->readyFrames = 0;
            if (obj->retryTimer > 29) {
                Serial_StopCommunication();
                obj->callback = LinkHandshake_UpdateRestartState;
                obj->restartPending = TRUE;
                return;
            }
            obj->retryTimer++;
            if (LinkHandshake_AdvanceTimeout(obj))
                obj->finished = TRUE;
            obj->errorFrames = 0;
        }
    }
}

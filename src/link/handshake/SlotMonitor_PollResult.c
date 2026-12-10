#include "global.h"
#include "link/handshake/slot_monitor.h"

s32 Serial_DetectRoleAndEnableInterrupt(void);
void SerialLink_ResetMultiplayer(void);

void SlotMonitor_PollResult(struct SlotMonitor *obj)
{
    obj->ticks++;
    obj->role = Serial_DetectRoleAndEnableInterrupt();
    if (obj->role < 0) {
        if (obj->roleRetryTimer > 29) {
            SerialLink_ResetMultiplayer();
            obj->role = Serial_DetectRoleAndEnableInterrupt();
            obj->roleRetryTimer = 0;
        } else {
            obj->roleRetryTimer++;
        }
    } else {
        obj->callback = LinkHandshake_UpdateSearch;
        obj->sendWord = HANDSHAKE_SEARCH | obj->config;
        obj->errorFrames = 0;
        obj->readyFrames = 0;
        obj->roleRetryTimer = 0;
        return;
    }
    if (LinkHandshake_AdvanceTimeout(obj))
        obj->finished = 1;
    obj->errorFrames = 0;
    obj->readyFrames = 0;
}

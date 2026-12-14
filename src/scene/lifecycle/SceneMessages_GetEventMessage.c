#include "global.h"

extern u32 *gEventBytecodePtrs[];

/* The demo manager's event table: per scene, per step, a null-ended list of messages. */
u32 SceneMessages_GetEventMessage(u32 scene, u32 step, u32 index)
{
    u32 *steps = gEventBytecodePtrs[scene];
    if (steps != 0) {
        u32 *messages = (u32 *)steps[step];
        if (messages != 0)
            return messages[index];
    }
    return 0;
}

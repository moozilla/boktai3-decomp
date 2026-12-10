#include "global.h"
#include "player/player.h"
#include "engine/engine.h"

u32 Player_CollectCallbackFlags(struct Player *p)
{
    u32 result = 0;
    s32 i = 0;
    void **callback = p->flagCallbacks;
    for (;;) {
        if (*callback)
            result |= Callback_InvokeActor(p, *callback);
        callback++;
        if (++i > 2)
            return result;
    }
}

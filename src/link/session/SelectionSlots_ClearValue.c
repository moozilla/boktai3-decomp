#include "global.h"
#include "scene/areas/area_effect_link.h"
static inline struct LinkSessionData *LinkSession_GetData(void)
{
    if (!gLinkSession || gLinkSession->unavailable)
        return NULL;
    return (struct LinkSessionData *)gLinkSession->sessionData;
}
s32 SelectionSlots_ClearValue(void *unused, s32 value)
{
    struct LinkSessionData *data = LinkSession_GetData();
    s32 i;
    if (!data)
        return -1;
    for (i = 0; i < 5; i++) {
        if (data->playerKinds[i] == value)
            data->playerKinds[i] = (u8)data->playerKinds[i] | 0xFF;
    }
    return 0;
}

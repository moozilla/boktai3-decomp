#include "global.h"
#include "scene/areas/area_effect_link.h"
// Stores a kind in the first empty (-1) of five player kind slots; returns 1; 0 when full; -1 without session data
static inline struct LinkSessionData *LinkSession_GetData(void)
{
    if (!gLinkSession || gLinkSession->unavailable)
        return NULL;
    return (struct LinkSessionData *)gLinkSession->sessionData;
}
s32 LinkSession_AddPlayerKind(s32 kind)
{
    struct LinkSessionData *data = LinkSession_GetData();
    s32 i;
    if (!data)
        return -1;
    for (i = 0; i < 5; i++) {
        if (data->playerKinds[i] == -1) {
            data->playerKinds[i] = kind;
            return 1;
        }
    }
    return 0;
}

#include "global.h"
#include "scene/areas/area_effect_link.h"
// Script command: writes the local player index to a script reference
void Script_ReadReference(void *);
void Script_WriteReferenceValue(void *, u32, s32);

static inline s32 LinkSession_GetLocalPlayer(void)
{
    if (!gLinkSession)
        return -1;
    return gLinkSession->localPlayer;
}
s32 LinkSession_GetLocalPlayerFromScript(void)
{
    u32 context[2];
    s32 value = LinkSession_GetLocalPlayer();
    Script_ReadReference(context);
    Script_WriteReferenceValue(context, 0, value);
    return value;
}

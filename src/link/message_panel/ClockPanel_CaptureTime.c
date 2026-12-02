#include "global.h"
#include "system/clock/sun_clock.h"
#include "scene/areas/area_effect_link.h"
u8 SunClock_GetPhase(void);
void ClockPanel_CaptureTime(struct AreaEffectLinkState *p)
{
    struct LinkExchangeRecord *record = (struct LinkExchangeRecord *)p->sessionData;
    s32 i;

    for (i = 0; i < 2; i++) {
        p->actorValues[i] = 0;
        p->configuration.menu.unknown234[i] = 0;
        p->configuration.menu.unknown238[i] = 0;
    }
    if (gLinkSession && gLinkSession->localPlayer == 0)
        record->time = gSunClock.extra6 * 15 + gSunClock.extra7;
    else
        record->time = 0;
    record->sunPhase = SunClock_GetPhase();
}

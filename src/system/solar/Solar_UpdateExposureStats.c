#include "global.h"
#include "engine/engine_globals.h"
#include "engine/input.h"
#include "player/player.h"
#include "system/solar/solar_measurement_task.h"
// Per-frame sunlight bookkeeping: accumulates exposure totals and sunlight points and item aging then runs the saturation update; called by Solar_Update
/* Solar exposure tick, called from Solar_UpdateMeasurement after each
 * sample: accumulates exposure totals in the game-state block (offsets
 * 0x504, 0x520, 0x528, 0x77C) every 64 frames. Field roles are tentative. */
extern u8 *gGameState;
void Solar_SaveExposureTimestamp(void);
s32 SolarFruit_GetInventorySlot(s32);
s32 Div(s32, s32);
void Inventory_AgeItems(s32);
void Solar_UpdateSaturatedExposure(struct SolarMeasurementTask *);

static inline u32 Test(u32 *p, u32 mask)
{
    return *p & mask;
}
#define GS32(o) (*(s32 *)(gGameState + (o)))
#define GS16(o) (*(s16 *)(gGameState + (o)))

void Solar_UpdateExposureStats(struct SolarMeasurementTask *obj)
{
    if ((*(u8 **)gPlayers) == NULL)
        return;
    if (gEngineFlags & 0x1800)
        return;
    if ((gEngineFlags & 0x200) || *(s32 *)((*(u8 **)gPlayers) + 0x1c) == 2) {
        s32 *p = &GS32(0x504);
        if (*p <= 29999) {
            if (GS16(0x874) > 0 && !(obj->frame & 0x3f)) {
                if ((*p += obj->gain) > 29999) {
                    GS32(0x504) = 30000;
                    Solar_SaveExposureTimestamp();
                }
            }
        } else if (GS16(0x876) > 2) {
            Solar_SaveExposureTimestamp();
        }
    } else {
        if ((*(u16 *)gPadState))
            obj->idle = 0;
        else if (obj->idle <= 0x383)
            obj->idle++;
        if (GS16(0x874) > 0 && !(obj->frame & 0x3f)) {
            if (obj->idle <= 0x383) {
                {
                    s32 *p = &GS32(0x520);
                    if (*p <= 0x7FFFFFFE) {
                        s32 t = *p + GS16(0x876);
                        if (t < 0)
                            *p = 0x7FFFFFFF;
                        else
                            *p = t;
                    }
                }
                if (GS32(0x77C) <= 9998) {
                    u32 q;
                    if ((*(u8 **)gPlayers) != NULL &&
                        Test((u32 *)((*(u8 **)gPlayers) + 0x444), 0x80000))
                        obj->frac += ((GS16(0x876) >> 1) + 5) * 2;
                    else
                        obj->frac += (GS16(0x876) >> 1) + 5;
                    if (GS16(0x50) > 7 && SolarFruit_GetInventorySlot(GS16(0x54)) == 6) {
                        s32 m = Div(GS16(0x40), 10) + 2;
                        if (m > 7)
                            m = 7;
                        obj->frac *= m;
                    }
                    q = obj->frac >> 4;
                    obj->frac -= q << 4;
                    if ((GS32(0x77C) += q) > 9999)
                        GS32(0x77C) = 9999;
                }
                {
                    s32 *p = &GS32(0x528);
                    if (*p <= 0x7FFFFFFE) {
                        s32 t = *p + GS16(0x876);
                        if (t < 0)
                            *p = 0x7FFFFFFF;
                        else
                            *p = t;
                        GS32(0x52C)++;
                    }
                }
                if (!(obj->frame & 0x7f))
                    Inventory_AgeItems(GS16(0x876));
            }
            {
                s32 *p = &GS32(0x504);
                if (*p <= 29999) {
                    if ((*p += obj->gain) > 29999) {
                        GS32(0x504) = 30000;
                        Solar_SaveExposureTimestamp();
                    }
                }
            }
        }
        Solar_UpdateSaturatedExposure(obj);
    }
    obj->frame++;
}

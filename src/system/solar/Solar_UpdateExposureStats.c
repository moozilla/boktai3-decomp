#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/input.h"
#include "engine/word_flags.h"
#include "player/player.h"
#include "system/solar/solar_measurement_task.h"
void Solar_SaveExposureTimestamp(void);
s32 Lens_GetInventorySlot(s32);
s32 Div(s32, s32);
void Inventory_AgeItems(s32);
void Solar_UpdateSaturatedExposure(struct SolarMeasurementTask *);

void Solar_UpdateExposureStats(struct SolarMeasurementTask *obj)
{
    if (gPlayers[0] == NULL)
        return;
    if (gEngineFlags & 0x1800)
        return;
    if ((gEngineFlags & 0x200) || gPlayers[0]->kind == 2) {
        s32 *p = &gGameState->solarExposure;
        if (*p <= 29999) {
            if (gGameState->sunIntensity > 0 && !(obj->frame & 0x3f)) {
                if ((*p += obj->gain) > 29999) {
                    gGameState->solarExposure = 30000;
                    Solar_SaveExposureTimestamp();
                }
            }
        } else if (gGameState->sunLevel > 2) {
            Solar_SaveExposureTimestamp();
        }
    } else {
        if (gPadState[0].held)
            obj->idle = 0;
        else if (obj->idle <= 899)
            obj->idle++;
        if (gGameState->sunIntensity > 0 && !(obj->frame & 0x3f)) {
            if (obj->idle <= 899) {
                {
                    s32 *p = &gGameState->solarEnergyTotal;
                    if (*p <= 0x7FFFFFFE) {
                        s32 t = (u32)*p + gGameState->sunLevel;
                        if (t < 0)
                            *p = 0x7FFFFFFF;
                        else
                            *p = t;
                    }
                }
                if (gGameState->carriedSoll <= 9998) {
                    u32 q;
                    if (gPlayers[0] && WordFlags_Test(&gPlayers[0]->statBonusFlags, 0x80000))
                        obj->frac += ((gGameState->sunLevel >> 1) + 5) * 2;
                    else
                        obj->frac += (gGameState->sunLevel >> 1) + 5;
                    if (gGameState->itemSlot > 7 &&
                        Lens_GetInventorySlot(gGameState->selectedLensSlot) == 6) {
                        s32 m = Div(gGameState->level, 10) + 2;
                        if (m > 7)
                            m = 7;
                        obj->frac *= m;
                    }
                    q = obj->frac >> 4;
                    obj->frac -= q << 4;
                    {
                        s32 *balance = &gGameState->carriedSoll;
                        if ((*balance += q) > 9999)
                            gGameState->carriedSoll = 9999;
                    }
                }
                {
                    s32 *p = &gGameState->sunLevelTotal;
                    if (*p <= 0x7FFFFFFE) {
                        s32 t = (u32)*p + gGameState->sunLevel;
                        if (t < 0)
                            *p = 0x7FFFFFFF;
                        else
                            *p = t;
                        gGameState->sunSampleCount++;
                    }
                }
                if (!(obj->frame & 0x7f))
                    Inventory_AgeItems(gGameState->sunLevel);
            }
            {
                s32 *p = &gGameState->solarExposure;
                if (*p <= 29999) {
                    if ((*p += obj->gain) > 29999) {
                        gGameState->solarExposure = 30000;
                        Solar_SaveExposureTimestamp();
                    }
                }
            }
        }
        Solar_UpdateSaturatedExposure(obj);
    }
    obj->frame++;
}

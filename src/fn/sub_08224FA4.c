#include "global.h"
#include "ram.h"
#include "area_effect_link.h"
extern u32 gUnk_03004278, gUnk_03003A00;
extern u16 gUnk_03004270, gUnk_03004274, gUnk_0300427C;
void m4aMPlayAllStop(void);
void m4aSoundVSyncOff(void);
void InterruptsAndVideo_WaitForVBlank(void);
void Solar_StopMeasurement(void);
void Rtc_Protect(void);
void Serial_StopCommunication(void);
void rfu_setREQCallback(void (*callback)(u16, u16));
void rfu_REQ_stopMode(void);
u16 rfu_waitREQComplete(void);
u32 System_ShutdownAndSoftReset(void)
{
    gUnk_03004278 = 0;
    gUnk_03003A00 = 0;
    gUnk_03004270 = 0;
    gUnk_03004274 = 0;
    gUnk_0300427C = 0;
    m4aMPlayAllStop();
    m4aSoundVSyncOff();
    InterruptsAndVideo_WaitForVBlank();
    InterruptsAndVideo_WaitForVBlank();
    Solar_StopMeasurement();
    Rtc_Protect();
    if (gLinkSession || gSlotMonitor)
        Serial_StopCommunication();
    rfu_setREQCallback(0);
    rfu_REQ_stopMode();
    if (rfu_waitREQComplete() == 0)
        SoftReset(0xDC);
    else
        SoftReset(0xDC);
    return 0;
}

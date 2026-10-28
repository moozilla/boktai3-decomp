#include "global.h"
#include "ram.h"
struct S {
    u8 p[0x19];
    u8 b;
};
extern u16 gUnk_030054BC;
void Solar_StopMeasurement(void);
void Solar_PauseMeasurement(void)
{
    if (((struct S *)gSolarController)) {
        if (((struct S *)gSolarController)->b)
            Solar_StopMeasurement();
        gUnk_030054BC = 1;
    }
}

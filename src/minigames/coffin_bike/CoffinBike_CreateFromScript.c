#include "minigames/coffin_bike/coffin_bike.h"
#include "global.h"
u32 CoffinBike_UpdateTask(struct CoffinBike *);
s32 MotionActor_Destroy(void *);
s32 CoffinBike_InitFromScript(struct CoffinBike *);

struct CoffinBike *CoffinBike_CreateFromScript(void)
{
    struct CoffinBike *bike = Task_Create(6, sizeof(*bike));
    if (bike) {
        Task_SetCallbacks(bike, (void (*)(void *))CoffinBike_UpdateTask,
                          (void (*)(void *))MotionActor_Destroy);
        if (CoffinBike_InitFromScript(bike) < 0) {
            Task_Kill(bike);
            return 0;
        }
    }
    return bike;
}

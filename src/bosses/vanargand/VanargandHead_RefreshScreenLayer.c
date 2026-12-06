#include "global.h"
// Wrapper that calls ActorDisplay_RefreshScreenLayer on the display
void ActorDisplay_RefreshScreenLayer(void *);

void VanargandHead_RefreshScreenLayer(void *display)
{
    ActorDisplay_RefreshScreenLayer(display);
}

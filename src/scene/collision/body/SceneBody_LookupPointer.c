#include "global.h"
// Forwards to SceneBody_FindByPointer; uncalled wrapper
void *SceneBody_FindByPointer(void *);

void *SceneBody_LookupPointer(void *p)
{
    return SceneBody_FindByPointer(p);
}

#include "global.h"
#include "engine/math/scene_vec.h"
void *ResourceRegistry_GetResource(int);
int Script_GetKeywordValue(int, int);
int Script_SeekToKeyword(int);
int Script_GetValue(void);
void Terrain_GetBoxMinPosition(u16, void *);
int SlidingDoors_Append(void *, u16, void *, int, u8, u8, u8, int, int, int, int, void *, u8, int);
int SlidingDoors_ScriptAppend(void)
{
    int args[4];
    struct ContactPosition position;
    void *p;
    u16 id;
    int animationIndex;
    u8 activationFlags, variant, orientation;
    int type, paletteBank, maxLift;
    u8 hideOutsideRegion;
    int interactionScript, autoActivate, i;
    p = ResourceRegistry_GetResource(0x85e6);
    if (!p)
        return -1;
    id = Script_GetKeywordValue('n', 0);
    animationIndex = Script_GetKeywordValue('d', 0);
    activationFlags = Script_GetKeywordValue('f', 0);
    variant = Script_GetKeywordValue('s', 0);
    orientation = Script_GetKeywordValue('r', 0);
    type = Script_GetKeywordValue('v', 0);
    paletteBank = Script_GetKeywordValue('c', 0);
    maxLift = Script_GetKeywordValue('h', 400);
    hideOutsideRegion = Script_GetKeywordValue('m', 0);
    if (Script_SeekToKeyword('k')) {
        interactionScript = Script_GetValue();
        autoActivate = Script_GetValue();
        for (i = 0; i < 4; i++)
            args[i] = Script_GetValue();
    } else {
        interactionScript = 0;
        autoActivate = 0;
    }
    if (Script_SeekToKeyword('t'))
        Terrain_GetBoxMinPosition(Script_GetValue(), &position);
    else {
        if (Script_SeekToKeyword('p')) {
            position.x = Script_GetValue();
            position.y = Script_GetValue();
            position.z = Script_GetValue();
        } else {
            position.x = 0;
            position.y = 0;
            position.z = 0;
        }
    }
    return SlidingDoors_Append(p, id, &position, animationIndex, activationFlags, variant,
                               orientation, type, maxLift, interactionScript, autoActivate, args,
                               hideOutsideRegion, paletteBank);
}

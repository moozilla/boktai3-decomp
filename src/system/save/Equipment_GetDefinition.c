#include "global.h"
extern const u8 gEquipmentDefinitions[];

u8 *Equipment_GetDefinition(u32 a)
{
    return (u8 *)gEquipmentDefinitions + (a << 5);
}

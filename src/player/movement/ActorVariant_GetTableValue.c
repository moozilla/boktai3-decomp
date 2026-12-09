#include "global.h"
extern const u16 gActorVariantValuesKind0[], gActorVariantValuesKind1[], gActorVariantValuesKind2[], gActorVariantValuesKind3[];
s32 ActorVariant_GetTableValue(s32 kind, s32 index)
{
    s32 result;
    if (kind == 0)
        result = gActorVariantValuesKind0[index];
    else if (kind == 1)
        result = gActorVariantValuesKind1[index];
    else if (kind == 2)
        result = gActorVariantValuesKind2[index];
    else if (kind == 6)
        result = gActorVariantValuesKind3[index];
    else
        return 0;
    return result;
}

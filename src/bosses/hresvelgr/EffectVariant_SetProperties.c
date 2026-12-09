#include "global.h"
static const u32 sHresvelgrEffectVariantValues[] = {2, 3, 4, 3, 2, 1, 0, 1, 2, 3, 4, 3, 2, 1, 0, 1};
static const s32 sHresvelgrEffectVariantKinds[] = {1, 1, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 3, 1, 1};
struct EffectVariant {
    u32 flags;
    u8 unknown4[2];
    u8 variant;
    u8 unknown7[9];
    u16 value;
};
void EffectVariant_SetProperties(struct EffectVariant *effect, s32 variant)
{
    s32 index = (variant & 0xFF) >> 4;
    effect->variant = variant;
    effect->value = sHresvelgrEffectVariantValues[index];
    effect->flags &= ~12;
    switch (sHresvelgrEffectVariantKinds[index]) {
        case 1:
            effect->flags |= 4;
            break;
        case 2:
            effect->flags |= 8;
            break;
        case 3:
            effect->flags |= 12;
            break;
    }
}

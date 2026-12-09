#include "global.h"
extern const u32 gHresvelgrEffectVariantValues[];
extern const s32 gHresvelgrEffectVariantKinds[];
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
    effect->value = gHresvelgrEffectVariantValues[index];
    effect->flags &= ~12;
    switch (gHresvelgrEffectVariantKinds[index]) {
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

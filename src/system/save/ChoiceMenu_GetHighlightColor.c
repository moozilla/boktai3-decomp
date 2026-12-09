#include "global.h"
extern const u8 gChoiceMenuHighlightThresholds[];
extern const u8 gChoiceMenuHighlightColors[];
u8 ChoiceMenu_GetHighlightColor(s32 value)
{
    s32 limit = gChoiceMenuHighlightThresholds[0];
    s32 i;

    for (i = 0; i <= 5; i++) {
        if (value <= limit)
            return gChoiceMenuHighlightColors[i];
        limit += gChoiceMenuHighlightThresholds[i];
    }
    return gChoiceMenuHighlightColors[0];
}

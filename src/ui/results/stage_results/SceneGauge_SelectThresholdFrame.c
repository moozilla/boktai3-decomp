#include "global.h"
#include "ui/results/stage_results.h"

s32 AnimSprite_SelectGlyph(void *, void *, u32);
static const u8 sSceneGaugeThresholds[] = {0x4B, 0x37, 0x2D, 0x19};

s32 SceneGauge_SelectThresholdFrame(struct StageResults *results, s32 value)
{
    s32 level = -1;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (value >= sSceneGaugeThresholds[i]) {
            level = i;
            break;
        }
    }
    if (level < 0)
        level = 4;
    results->spriteIds[5] = level + 0x22;
    AnimSprite_SelectGlyph(&results->sprites[5], results->animation, results->spriteIds[5]);
    return level;
}

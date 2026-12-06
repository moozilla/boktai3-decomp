#include "effects/healing/healing_effect.h"
#include "engine/engine.h"
#include "ui/hud/stage_icon_display.h"
// Loads the icon atlas and initializes the recovery or attack icon sprite above the owner

struct IconHeader {
    u32 words[8];
};

void HealthBurstEffect_InitIcon(struct HealthBurstEffect *effect)
{
    struct IconHeader *source = (struct IconHeader *)ScriptProc_Start(0xCB05, 0x5D04);
    struct IconHeader header = *source;
    u32 icon;

    ResourceHeader_Relocate(&header, source);
    icon = effect->mode == 0 ? HEALTH_BURST_RECOVERY_ICON : HEALTH_BURST_ATTACK_ICON;
    effect->targetPosition.x = effect->startPosition.x - 8;
    effect->targetPosition.y = effect->startPosition.y - 40;
    effect->targetPosition.z = effect->startPosition.z;
    AnimSprite_InitLinked(&effect->icon, &header, HEALTH_BURST_ICON_ATLAS_OFFSET + icon, 50, 1, 0, 60, &effect->startPosition);
    effect->icon.scaleY = 34;
    effect->icon.scaleX = 34;
}

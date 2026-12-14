#include "global.h"
#include "player/player.h"
#include "engine/engine.h"

// confidence=low: consumes pendingActionMode and refreshes the selected action's presentation.
void Player_UpdateLinkModeMovement(struct Player *);
void Player_UpdateActionModeMovement(struct Player *);
void Player_InitVisualResources(struct Player *);
s32 Player_GetUsableEnchantment(struct Player *);
s32 Player_IsEnchantmentAvailable(struct Player *, s32);
static inline void ApplyActionMode(struct Player *p, u32 mode, u32 resource)
{
    if (p->actionMode != 5) {
        p->actionEighteenParameter = resource;
        p->actionEighteenDuration = 32;
    }
    p->actionMode = mode;
    if (gEngineFlags & 0x1000)
        p->updateCallback = Player_UpdateLinkModeMovement;
    else
        p->updateCallback = Player_UpdateActionModeMovement;
    p->unk419 = 0;
    p->body.keyframeDisplay = &p->animation;
    p->body.sprite = 0;
    p->visualPosition = &p->animation.position;
}
void Player_ApplyLatchedActionMode(struct Player *p)
{
    u32 mode;
    s32 enchantment;
    if (p->modeChangePending) {
        mode = p->pendingActionMode;
        if (mode == 1)
            ApplyActionMode(p, mode, 0x16F);
        else if (mode == 2)
            ApplyActionMode(p, mode, 0x39);
        else if (mode == 0)
            ApplyActionMode(p, mode, 0x2A);
        else
            ApplyActionMode(p, 1, 0x16F);
        Player_InitVisualResources(p);
        p->savedSpriteResource = 0xFFFF;
        enchantment = Player_GetUsableEnchantment(p) + 1;
        p->actionVariant = enchantment;
        p->baseActionVariant = enchantment + 1;
        p->animation.paletteBank = p->baseSpriteResource;
        p->actionRequest.enabled = Player_IsEnchantmentAvailable(p, p->actionRequest.kind);
        p->modeChangePending = 0;
    }
}

#ifndef GUARD_POSITIONED_EFFECT_COORDINATES_H
#define GUARD_POSITIONED_EFFECT_COORDINATES_H
#include "scene/collision/contact_position.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/sprite.h"

/* The background layer that draws Vanargand's body (SceneBackdrop_Initialize loads map 0xA96A
 * on BG layer 1). `position` is its world anchor: half the head sprite's offset from the arena
 * center plus a sine bob (PositionedEffect_UpdateOscillatingCoordinates); the layer scrolls to
 * its screen projection every frame (ScreenPalette_ProjectPositionAt88). */
struct VanargandBackdrop {
    void *map;
    u32 unknown4;
    struct ContactPosition position;
    struct ContactPosition shifted; /* position - (256, 0, 256): where the sprite arc starts. */
};

/* Six sprites spaced evenly from *start to *end (PositionedEffect_InterpolateArcNodes;
 * Vanargand_InitSpriteGroup sets them up). */
struct PositionedArc {
    struct DisplaySequenceSprite nodes[6];
    struct SpriteRenderResource animation; /* 0x108: sprite resource 0x89CB, shared by the six */
    struct ContactPosition *start, *end;
};
#endif

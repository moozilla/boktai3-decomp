#ifndef GUARD_SPRITE_H
#define GUARD_SPRITE_H
#include "scene/collision/contact_position.h"
/* Legacy palette/paletteVariant names hold signed X/Y scales in the renderer.
 * unknown4 stores linked/visible; unknownA[0] selects the owning list. */
/* DisplaySequenceSprite.flags */
#define DISPLAY_SPRITE_HIDDEN 1   /* not drawn (tutorial Otenko blinks by toggling it) */
#define DISPLAY_SPRITE_MIRRORED 4 /* drawn flipped left-right (set from Anim_SetSequence's flip) */
#define DISPLAY_SPRITE_HIDE_ODD_PHASE 0x200  /* not drawn on odd scene effect palette phases */
#define DISPLAY_SPRITE_HIDE_EVEN_PHASE 0x400 /* not drawn on even scene effect palette phases */
#define DISPLAY_SPRITE_AFFINE 0x2 /* drawn through an affine matrix: rotated by attribute, scaled by palette and paletteVariant (Sprite_AllocateAffine) */
#define DISPLAY_SPRITE_SCREEN_SPACE 0x10 /* the position is not projected through the camera */
#define DISPLAY_SPRITE_ALT_TILE_POOL 0x20 /* tiles come from the second OBJ tile pool */

struct DisplaySequenceSprite {
    u32 flags;
    u8 active; /* 4: nonzero while the sprite is linked into the display list */
    u8 unknown5;
    u8 attribute, priority, palette, paletteVariant;
    u8 unknownA[2];
    const u8 *resource;
    u16 frame;
    u8 frameIndex, elapsed, width, height, offsetX, offsetY;
    u32 attributes;
    struct ContactPosition position;
    struct DisplaySequenceSprite *previous, *next;
};
struct SpriteRenderPiece {
    u8 shape, unknown1;
    s8 x, y;
};
struct SpriteRenderFrame {
    u8 count, tileSize;
    u16 unknown2;
    u32 tileOffset, pieceOffset;
};
struct SpriteRenderResource {
    u8 flags, shape;
    u16 unknown2, unknown4, paletteKey;
    u8 width, height;
    s8 offsetX, offsetY;
    void *palette;
    u8 *tileData;
    struct SpriteRenderFrame *frames;
    u32 unknown18;
};
/* The eight-byte record beginning at DisplaySequenceSprite.frame. */
struct SpriteRenderAnimationState {
    s16 frame;
    u8 frameIndex, paletteOffset;
    u8 width, height;
    s8 x, y;
};
#endif

#ifndef GUARD_SCENE_INPUT_H
#define GUARD_SCENE_INPUT_H
#include "engine/engine.h"
#include "scene/collision/contact_position.h"
#include "engine/video/palette_pulse.h"
#include "scene/collision/contact_actor.h"
#include "engine/video/anim_sprite.h"
#include "engine/input.h"

struct SceneInputPackedPosition {
    u32 x : 16, y : 16, z : 16;
};
/* Selection grid flags: slot groups and action buttons that cannot be selected (provisional). */
#define SCENE_GRID_NO_INVENTORY     0x01
#define SCENE_GRID_NO_CATALOG       0x02
#define SCENE_GRID_NO_FIRST_BUTTON  0x04
#define SCENE_GRID_NO_SECOND_BUTTON 0x08
#define SCENE_GRID_NO_THIRD_BUTTON  0x10
#define SCENE_GRID_NO_BUTTONS                                                                      \
    (SCENE_GRID_NO_FIRST_BUTTON | SCENE_GRID_NO_SECOND_BUTTON | SCENE_GRID_NO_THIRD_BUTTON)

/* Two sprites sharing one resource, shown as glyphs (SceneInput_SetGlyphPair): the shop's
 * and the storage screen's mode menu. */
struct SceneInputGlyphPair {
    struct AnimSpriteResource resource;
    struct AnimSprite widgets[2];
};

/* The same with start and target positions: two sprites that fly between cells. */
struct SceneInputPair {
    struct AnimSpriteResource resource;
    struct AnimSprite widgets[2];
    struct ContactPosition targets[2];
    u16 frame, duration;
};

s32 AnimSprite_SelectGlyph(void *, void *, u32);
s32 AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, u32, void *);
void SceneInput_BeginChoice(struct AnimSprite *, void *, u8 *, u32, u8 *);
s32 SceneInput_TickChoice(struct AnimSprite *, void *, u8 *, u8 *);
void SceneInput_InitGlyphPair(struct SceneInputGlyphPair *);
void SceneInput_DestroyGlyphPair(struct SceneInputGlyphPair *);
s32 SceneInput_MapGlyphIndex(s32);
void SceneInput_SetGlyphPair(struct SceneInputGlyphPair *, s32, s32);
void SceneInput_GetGridPosition(struct ContactPosition *, s32);
void SceneInput_InitMarkerPair(struct SceneInputPair *);
void SceneInput_DestroyMarkerPair(struct SceneInputPair *);
#endif

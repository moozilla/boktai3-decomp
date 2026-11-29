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
#define SCENE_GRID_NO_INVENTORY 0x01
#define SCENE_GRID_NO_CATALOG 0x02
#define SCENE_GRID_NO_FIRST_BUTTON 0x04
#define SCENE_GRID_NO_SECOND_BUTTON 0x08
#define SCENE_GRID_NO_THIRD_BUTTON 0x10
#define SCENE_GRID_NO_BUTTONS \
    (SCENE_GRID_NO_FIRST_BUTTON | SCENE_GRID_NO_SECOND_BUTTON | SCENE_GRID_NO_THIRD_BUTTON)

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
void SceneInput_InitGlyphPair(struct SceneInputPair *);
void SceneInput_DestroyGlyphPair(struct SceneInputPair *);
s32 SceneInput_MapGlyphIndex(s32);
void SceneInput_SetGlyphPair(struct SceneInputPair *, s32, s32);
void SceneInput_GetGridPosition(struct ContactPosition *, s32);
void SceneInput_InitMarkerPair(struct SceneInputPair *);
void SceneInput_DestroyMarkerPair(struct SceneInputPair *);
#endif

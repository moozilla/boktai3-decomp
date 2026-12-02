#ifndef GUARD_DIRECTIONAL_SPRITE_EFFECT_H
#define GUARD_DIRECTIONAL_SPRITE_EFFECT_H
#include "engine/engine.h"
#include "player/player.h"
#include "engine/video/display_sequence.h"

void DirectionalSpriteEffect_Activate(struct Player *);
enum {
    DIRECTIONAL_SPRITE_LAUNCH_HEIGHT = 190,
    DIRECTIONAL_SPRITE_LAUNCH_RADIUS = 240,
    DIRECTIONAL_SPRITE_LAUNCH_SPEED = 10,
};

enum {
    DIRECTIONAL_SPRITE_OPPOSITE_HEIGHT = 230,
    DIRECTIONAL_SPRITE_OPPOSITE_RADIUS = 170,
};

void DirectionalSpriteEffect_LaunchFromFacing(struct Player *, u32,
                                              union DirectionalSpritePosition *);
void DirectionalSpriteEffect_PlaceOppositeAngle(struct Player *, s32,
                                                union DirectionalSpritePosition *);
void DirectionalSpriteEffect_RemoveSprite(struct Player *);
void DirectionalSpriteEffect_InitSprite(struct Player *);
#endif

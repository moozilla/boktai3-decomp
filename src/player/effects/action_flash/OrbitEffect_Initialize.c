#include "engine/engine.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_position.h"
#include "scene/scene_animation.h"

struct GlowTask;
struct OrbitEffect;

struct OrbitSpriteGroup {
    struct DisplaySequenceSprite first;
    struct SceneAnimation firstAnimation;
    struct DisplaySequenceSprite second;
    struct SceneAnimation secondAnimation;
    u8 rising;
    u8 bursting;
    u8 red, green, blue;
    s8 riseSpeed;
    u16 timer;
    void (*update)(struct GlowTask *);
    struct OrbitEffect *owner;
};
struct OrbitEffect {
    u8 pad0[0x18];
    u8 variant;
    u8 pad19[7];
    struct OrbitSpriteGroup group;
};

void ActionFlashBurst_UpdateGlowRise(struct GlowTask *);

static inline void OrbitSprite_SetInitialFrame(struct DisplaySequenceSprite *sprite, u16 frame)
{
    sprite->frame = frame;
}

void OrbitEffect_Initialize(struct OrbitEffect *p, struct ContactPosition *position)
{
    struct OrbitSpriteGroup *g = &p->group;
    u32 firstPalette;
    u32 secondPalette;
    struct SceneAnimation *anim;
    struct DisplaySequenceSprite *secondSprite;

    if (!p->variant) {
        firstPalette = 0;
        secondPalette = 3;
        g->red = 31;
        g->green = 31;
        g->blue = 20;
    } else {
        firstPalette = 6;
        secondPalette = 2;
        g->red = 20;
        g->green = 0;
        g->blue = 0;
    }
    anim = &g->firstAnimation;
    AnimData_Load(anim, 0x210E);
    Sprite_Init(&g->first, anim, 0);
    OrbitSprite_SetInitialFrame(&g->first, 1);
    AnimData_SelectPaletteBank(anim, firstPalette + 0x4B);
    g->first.priority = 2;
    g->first.flags |= 1;
    g->first.position = *position;
    secondSprite = &g->second;
    anim = &g->secondAnimation;
    AnimData_Load(anim, 0x8639);
    Sprite_Init(secondSprite, anim, 0);
    OrbitSprite_SetInitialFrame(secondSprite, 0);
    AnimData_SelectPaletteBank(anim, secondPalette + 0x153);
    secondSprite->priority = 1;
    secondSprite->flags |= 1;
    g->riseSpeed = 0x24;
    g->owner = p;
    g->rising = 0;
    g->bursting = 0;
    g->update = ActionFlashBurst_UpdateGlowRise;
}

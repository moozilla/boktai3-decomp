#include "global.h"
#include "engine/engine.h"
#include "objects/deck_cannons/cannon_battery_sprite_layout.h"
#include "objects/deck_cannons/cannon_battery_position_layout.h"
#include "scene/collision/contact_position.h"
struct CannonBatteryCannon {
    void (*update)(void *);
    void (*destroy)(void *);
    u8 animation[0x1C];
    struct CannonBatterySprite sprite;
    struct CannonBatteryPosition position;
    u8 unk48[8];
    u8 collider[0x54];
    struct CannonBatteryPosition initialPosition;
    u8 unkAC[0x24];
    u16 unkD0;
    u8 unkD2;
    u8 state;
};
u32 DeckCannon_LoadAnimation(void);
void Collider_SetBodyProperties(void *, s32, s32, s32);
void CallbackSlot_StartWhenTimerReady(void);
void DeckCannon_UpdateCannon(void *);
void DeckCannon_DestroyCannon(void *);
static const struct ContactPosition sDeckCannonColliderBounds = {96, 96, 96};
static const struct ContactPosition sDeckCannonColliderOffset = {0, 128};
void DeckCannon_InitCannon(struct CannonBatteryCannon *p, s32 x, s32 y, s32 z, s32 flip)
{
    struct CannonBatterySprite *sprite;
    void (*update)(void *);
    void (*destroy)(void *);
    DeckCannon_LoadAnimation();
    AnimData_Load(p->animation, 0x8D95);
    AnimData_SelectPaletteBank(p->animation, 0x8F);
    sprite = &p->sprite;
    Sprite_Init(sprite, p->animation, 0);
    p->position.x = x;
    p->position.y = y;
    p->position.z = z;
    p->initialPosition = p->position;
    p->sprite.mode = 2;
    sprite->frame = 0;
    p->state = 0;
    p->unkD2 = 0;
    p->unkD0 = 0;
    if (flip)
        p->sprite.flags |= 4;
    else
        p->sprite.flags &= ~4;
    Collider_Init(p->collider, 0, 0x4101, 0, 0x10, &sDeckCannonColliderBounds,
                  &sDeckCannonColliderOffset);
    Collider_SetPosition(p->collider, &p->position, 0);
    Collider_SetBodyProperties(p->collider, 0, 0x100, 0);
    Collider_SetCallback(p->collider, CallbackSlot_StartWhenTimerReady, p);
    Collider_Refresh(p->collider);
    update = DeckCannon_UpdateCannon;
    destroy = DeckCannon_DestroyCannon;
    p->update = update;
    p->destroy = destroy;
}

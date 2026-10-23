#define SpriteBurst_InitSprite  ActorGlyphTrail_InitSprite
#define SpriteBurst_SetCallback ActorGlyphTrail_SetState
#include "global.h"
struct SpriteBurst {
    u8 unknown0[0x18];
    u32 parameter;
    u8 unknown1C[0x50];
    u16 value;
    u8 unknown6E, state;
    u8 unknown70[2];
    u16 variant;
};
void ActorGlyphTrail_InitSprite(struct SpriteBurst *);
void ActorGlyphTrail_UpdateAnchor(struct SpriteBurst *);
void SpriteBurst_InitParticles(struct SpriteBurst *);
void ActorGlyphTrail_Update(void);
void ActorGlyphTrail_SetState(struct SpriteBurst *, void (*)(void));
s32 SpriteBurst_Init(struct SpriteBurst *p, u32 parameter, u32 value, u32 variant)
{
    p->parameter = parameter;
    p->value = value;
    p->variant = variant;
    p->state = 0;
    ActorGlyphTrail_InitSprite(p);
    ActorGlyphTrail_UpdateAnchor(p);
    SpriteBurst_InitParticles(p);
    ActorGlyphTrail_SetState(p, ActorGlyphTrail_Update);
    return 0;
}

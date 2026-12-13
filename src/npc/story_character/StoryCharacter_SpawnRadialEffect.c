#include "engine/math/random.h"
#include "npc/story_character/state_actor.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
extern s16 gSineTable[];
void *SpriteEffectController_Create(void *, void *, u32, u32, u32, u32, u32, u32, u32, u32, u32,
                                    u32, u32, u32, u32, u32, s32, s32);
// confidence=low: emits a radial effect around the actor tag's position.
void StoryCharacter_SpawnRadialEffect(struct StateActor *actor)
{
    struct StateActorPos velocity;
    struct StateActorPos *v;
    struct StateActorTag *tag = &actor->tag;
    s32 heading, bits, speed, frames;
    heading = (u8)Random_NextSample();
    bits = Random_NextSample();
    bits = (bits >> 4) & 63;
    v = &velocity;
    speed = bits + 32;
    v->x = Math_ShiftTowardZero(gSineTable[(heading + 64) & 255] * speed, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gSineTable[heading] * speed, 12);
    frames = ((Random_NextSample() >> 4) & 15) + 7;
    SpriteEffectController_Create(&tag->state, &velocity, 0x1C1E, 0xD43F, 0, 0, 17, 0, 2, 6, 0,
                                  frames, 0, 0, 0, 0, -4, -4);
}

#include "global.h"
#include "objects/pile_driver/pile_driver_rig.h"
#include "scene/collision/contact_position.h"
// Glow callback: rises and emits orbit particles then flashes the screen and starts the radial burst and switches to TimedSprite_UpdateFrames

struct GlowOwner {
    u8 pad0[0x1A];
    u8 cancelled;
};
struct GlowTask {
    u32 flags;
    u8 pad4[0x18];
    struct ContactPosition position;
    u8 pad24[0x24];
    u32 burstFlags;
    u8 pad4C[0x18];
    struct ContactPosition savedPosition;
    u8 pad6C[0x24];
    u8 rising;
    u8 bursting;
    u8 fadeRed, fadeGreen, fadeBlue;
    s8 riseSpeed;
    u16 timer;
    void (*callback)(void);
    struct GlowOwner *owner;
};
void RadialBurstEffect_EmitOrbitParticle(struct GlowOwner *, void *);
void RadialBurstEffect_DrainEnergyAndStartCue(struct GlowOwner *);
void RadialBurstEffect_StartBurst(struct GlowOwner *, void *);
void TimedSprite_UpdateFrames(void);
void Sound_PlaySong(u32);

#define GLOW_LAST_RISE_FRAME    47
#define SOUND_GLOW_BURST        0x165
#define GLOW_TRANSITION_TARGETS 0x1FFF

void ActionFlashBurst_UpdateGlowRise(struct GlowTask *p)
{
    p->flags &= ~1;
    if (++p->timer <= GLOW_LAST_RISE_FRAME) {
        p->position.y += p->riseSpeed;
        p->riseSpeed--;
        if (p->owner->cancelled != 0 && p->riseSpeed > 0)
            RadialBurstEffect_EmitOrbitParticle(p->owner, &p->position);
    } else if (p->owner->cancelled != 0) {
        p->flags |= 1;
        p->rising = 0;
    } else {
        Sound_PlaySong(SOUND_GLOW_BURST);
        ScreenTransition_SendCommand(0, 4, p->fadeRed, p->fadeGreen, p->fadeBlue,
                                     GLOW_TRANSITION_TARGETS, 0);
        RadialBurstEffect_DrainEnergyAndStartCue(p->owner);
        p->bursting = 1;
        p->flags |= 1;
        p->burstFlags &= ~1;
        p->savedPosition = p->position;
        p->callback = TimedSprite_UpdateFrames;
        p->timer = 0;
        RadialBurstEffect_StartBurst(p->owner, &p->position);
    }
}

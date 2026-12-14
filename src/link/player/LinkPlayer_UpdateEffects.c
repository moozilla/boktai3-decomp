#include "global.h"
#include "player/player.h"
// Per-frame link player effect update: scene mode visuals then palette then all attached particle and directional effects

void LinkPlayer_UpdateSceneModeEffects(struct Player *);
void LinkPlayer_AdvanceActionTick(struct Player *);
s32 LinkPlayer_UpdateScriptStatus(struct Player *, s32);
s32 LinkPlayer_SelectStatusVisualMode(struct Player *, s32);
s32 ActorEffect_SelectFlashingValue(struct Player *, s32);
void LinkPlayer_UpdatePalette(struct Player *, s32);
void SpriteEffect_UpdateBriefAnimation(struct Player *);
void Player_UpdateOrbitingAuraEffect(struct Player *);
void DirectionalEffect_UpdateParticles(struct Player *);
void Player_UpdateConvergingParticles(struct Player *);
void Callback_InvokeActor(void *, void *);

// confidence=low: per-frame link player update; refreshes effects and the world position.
void LinkPlayer_UpdateEffects(struct Player *p)
{
    LinkPlayer_UpdateSceneModeEffects(p);
    LinkPlayer_AdvanceActionTick(p);
    LinkPlayer_UpdatePalette(
        p, ActorEffect_SelectFlashingValue(
               p, LinkPlayer_SelectStatusVisualMode(p, LinkPlayer_UpdateScriptStatus(p, 0))));
    SpriteEffect_UpdateBriefAnimation(p);
    Player_UpdateOrbitingAuraEffect(p);
    DirectionalEffect_UpdateParticles(p);
    Player_UpdateConvergingParticles(p);
    {
        void **callback = &p->directionalEffectCallback;

        Callback_InvokeActor(p->directionalEffect, *callback);
    }
    p->effectPosition.x = p->body.position.x + p->resetValue6F8;
    p->effectPosition.y = p->body.position.y + p->resetValue6FA;
    p->effectPosition.z = p->body.position.z + p->resetValue6FC;
}

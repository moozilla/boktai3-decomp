#include "player/cues/player_cue_coordinates.h"
#include "global.h"
#include "player/player.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

s32 Player_GetControlFlags(void *, u32);
void CellObject_Init(void *, void *);
void Obj_StepPosition(void *);
void Actor_EmitTowardNearbyActors(void *);
void Collider_SetPosition(void *, void *, s32);
void ActorShadow_Disable(void *);
void ActorShadow_Enable(void *);
void ActorDebris_Show(void *);
void ActorDebris_Hide(void *);
void PlayerEffect_SetPaletteSource(void *, u32, void *);

void Player_ApplyControlPresentation(struct Player *p)
{
    if (!p->tetherStatusFlags) {
        if (Player_GetControlFlags(p, PLAYER_CONTROL_IGNORE_TERRAIN))
            p->body.movementProbe = NULL;
        else if (!p->body.movementProbe) {
            CellObject_Init(&p->surface, &p->body.position);
            p->body.movementProbe = &p->surface;
        }
    }
    Obj_StepPosition(&p->body);
    Actor_EmitTowardNearbyActors(&p->body);
    if (Player_GetControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER)) {
        p->collider.flags |= 4;
    } else {
        p->collider.flags &= ~4;
        Collider_SetPosition(&p->collider, &p->body.position, 0);
    }
    if (Player_GetControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE))
        AnimSprite_Hide(&p->animation);
    else
        AnimSprite_Show(&p->animation);
    if (Player_GetControlFlags(p, PLAYER_CONTROL_BLINK))
        p->animation.flags |= 0x200;
    else
        p->animation.flags &= ~0x200;
    if (Player_GetControlFlags(p, PLAYER_CONTROL_SHOW_SECONDARY))
        p->secondaryDrawFlags &= ~1;
    else
        p->secondaryDrawFlags |= 1;
    if (Player_GetControlFlags(p, PLAYER_CONTROL_HIDE_SHADOW) || !p->shadowEnabled)
        ActorShadow_Disable(p->shadow);
    else
        ActorShadow_Enable(p->shadow);
    if (Player_GetControlFlags(p, PLAYER_CONTROL_SHOW_ACTION_DISPLAY) &&
        !Player_GetControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE)) {
        ActorDebris_Show(p->actionDisplay);
        PlayerEffect_SetPaletteSource(p->actionDisplay, p->animation.paletteBank,
                                      p->animation.palette);
    } else
        ActorDebris_Hide(p->actionDisplay);
    p->body.position.y += p->actionCountdown;
    p->animation.position = PlayerCue_Coordinates(p)->position;
    p->animation.position.x += p->formCueParameterA;
    p->animation.position.y += p->terrainRecoveryCounter;
    p->animation.position.z += p->formCueParameterB;
    if (p->contactCueDuration) {
        s32 jitter;
        u32 random;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        random = *(const u16 *)(gRandomIndex * 2 + RANDOM_TABLE_ADDR);
        jitter = (random & 15) - 7;
        p->animation.position.x += jitter;
        p->animation.position.z -= jitter;
        p->contactCueDuration--;
    }
}

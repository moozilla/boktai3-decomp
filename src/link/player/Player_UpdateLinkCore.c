#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"
#include "player/movement/player_saved_position.h"
#include "link/session/link_session_state.h"
#include "scene/collision/scene_actor_damage_visibility.h"
extern struct AreaEffectLinkState *gLinkSession;
void Player_ResetActionState(struct Player *);
s32 Player_ApplyTerrainDamage(struct Player *);
void LinkPlayer_ResetToIdleState(struct Player *);
void Player_TickDamageBlink(struct Player *);
void Player_InitActionCallback(struct Player *);
void Player_PlayLocalSong(s32, u32);
s32 Callback_InvokeActor(void *, void *);
void LinkPlayer_UpdateEffects(struct Player *);
void Trap_UpdateProbeContacts(void *);
s32 Player_UpdateLinkCore(struct Player *p)
{
    Player_ResetActionState(p);
    if (p->kind == 1) {
        if (Player_ApplyTerrainDamage(p))
            LinkPlayer_ResetToIdleState(p);
        else
            Player_TickDamageBlink(p);
    }
    Player_InitActionCallback(p);
    if (p->actionRequestState) {
        Player_PlayLocalSong(p->slot, 0x393);
        p->actionRequestState = 0;
    }
    Callback_InvokeActor(p, p->updateCallback);
    LinkPlayer_UpdateEffects(p);
    gPlayerSlotStatus[p->slot] = p->kind;
    if (p->slot == SceneActorDamage_LocalPlayer()) {
        Player_SavePositionAndFacing(p);
    }
    p->lastContactFlags = 0;
    p->lastContactRewardFlags = 0;
    if (p->kind != 8) {
        p->trackedPosition = &p->position;
        Trap_UpdateProbeContacts(&p->trapProbeKind);
    }
    return 0;
}

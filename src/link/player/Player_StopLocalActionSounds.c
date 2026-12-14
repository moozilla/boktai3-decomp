#include "global.h"
#include "player/player.h"
#include "link/session/link_session_state.h"
#include "scene/collision/scene_actor_damage_visibility.h"
void Sound_StopSong(u32);
void Player_StopLocalActionSounds(struct Player *p)
{
    if (p->slot == LinkSession_GetLocalPlayer()) {
        if (p->actionMode != PLAYER_MODE_SABATA) {
            Sound_StopSong(0xd8);
        } else {
            Sound_StopSong(0x239);
            Sound_StopSong(0x202);
            Sound_StopSong(0x366);
        }
    }
}

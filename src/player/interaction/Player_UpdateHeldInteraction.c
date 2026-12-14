#include "global.h"
#include "player/player_status_flags.h"
#include "system/game_state/game_state.h"
#include "scene/motion/scene_facing.h"

// confidence=low: approaches the saved interaction position, then holds an energy-consuming action.
extern s16 gSineTable[];
s32 Player_GetMovementSpeed(void *);
s32 Math_Atan2(s32, s32);
void Player_UpdateFacingSide(void *);
s32 ActorVariant_GetTableValue(u32, u32);
s32 Player_SetAnimation(void *, s32, s32, s32);
void Player_EnterState(void *, s32, s32);
void Sound_PlaySong(u32);
void Sound_StopSong(u32);
static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
/* Approach the solar stand, charge the player, then release the interaction. */
void Player_UpdateHeldInteraction(struct Player *p)
{
    switch (p->statePhase) {
        case 0: {
            s32 x = p->resourceStationPosition.x - p->body.position.x;
            s32 z = p->resourceStationPosition.z - p->body.position.z;
            s32 speed = Player_GetMovementSpeed(p);
            p->actionVariant = 0;
            if (x * x + z * z <= speed * speed) {
                p->body.motion.x = x;
                p->body.motion.z = z;
                p->facing = p->resourceStationFacing;
                Player_UpdateFacingSide(p);
                Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0), 64, 1);
                if (p->facing > 4) {
                    p->heading = 0;
                    p->side = 1;
                } else {
                    p->heading = 0;
                    p->side = 0;
                }
                Player_EnterState(p, 8, 1);
            } else {
                s32 angle = Math_Atan2(x, z);
                p->body.motion.x = scale(gSineTable[(angle + 64) & 255] * speed);
                p->body.motion.z = scale(gSineTable[angle & 255] * speed);
                p->facing = SceneFacing_EightWay((u16)angle);
                Player_UpdateFacingSide(p);
                Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 1), 64, 1);
            }
            break;
        }
        case 1:
            if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 12), 64, 1)) {
                Sound_PlaySong(0xCB);
                if (!(p->inputKeys->held & A_BUTTON)) {
                    Player_EnterState(p, 8, 4);
                } else if (p->actionMode == PLAYER_MODE_SABATA) {
                    Sound_PlaySong(0x124);
                    Player_EnterState(p, 8, 3);
                } else if (p->energy >= p->maxEnergy) {
                    Sound_PlaySong(0x12E);
                    Player_EnterState(p, 8, 3);
                } else if (gGameState->carriedSoll > 0) {
                    Sound_PlaySong(0xD8);
                    p->chargeSoundActive = 1;
                    Player_EnterState(p, 8, 2);
                } else {
                    Sound_PlaySong(0x124);
                    Player_EnterState(p, 8, 3);
                }
            }
            break;
        case 2:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 13), 64, 1);
            if (!(p->inputKeys->held & A_BUTTON)) {
                Sound_StopSong(0xD8);
                p->chargeSoundActive = 0;
                Player_EnterState(p, 8, 4);
            } else if (p->energy >= p->maxEnergy) {
                Sound_StopSong(0xD8);
                p->chargeSoundActive = 0;
                Sound_PlaySong(0x12E);
                Player_EnterState(p, 8, 3);
            } else if (gGameState->carriedSoll <= 0) {
                Sound_StopSong(0xD8);
                p->chargeSoundActive = 0;
                Sound_PlaySong(0x124);
                Player_EnterState(p, 8, 3);
            } else {
                Player_AddStatusFlags(p, 0x40);
            }
            break;
        case 3:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 14), 64, 1);
            if (!(p->inputKeys->held & A_BUTTON)) {
                Player_EnterState(p, 8, 4);
            }
            break;
        case 4:
            if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 15), 64, 1)) {
                Player_EnterState(p, 0, 0);
                Player_UpdateFacingSide(p);
            }
            break;
    }
}

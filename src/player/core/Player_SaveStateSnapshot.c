#include "global.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "engine/ram.h"

void Player_SaveStateSnapshot(struct Player *p)
{
    s32 i;

    GameState_Store(positionX, p->body.position.x);
    GameState_Store(positionY, p->body.position.y);
    GameState_Store(positionZ, p->body.position.z);
    GameState_Store(facing, p->facing);
    GameState_Store(savedHeading, ((p->facing + 5) & 7) << 5);
    p->body.direction = gGameState->savedHeading;
    {
        s32 heading = gGameState->savedHeading;
        p->savedHeading = heading;
    }
    GameState_Store(form, p->actionMode);
    GameState_Store(savedTetherMode, p->state);
    if (p->actionMode == PLAYER_MODE_SABATA) {
        GameState_Store(alternateLife, p->life);
        GameState_Store(alternateEnergy, p->energy);
    } else {
        GameState_Store(life, p->life);
        GameState_Store(energy, p->energy);
    }
    GameState_Store(lifeMax, p->maxLife);
    GameState_Store(energyMax, p->maxEnergy);
    GameState_Store(tranceCharge, p->tranceCharge);
    GameState_Store(playerStatusValue, 0);
    gPlayerInteractionMode = p->sceneMode;
    gPlayerScriptState = p->unk536;
    gPlayerPassageState = p->active;
    for (i = 0; i < 2; i++)
        gPlayerInitialSlotValues[i] = p->scriptStatus[i];
    gPlayerSlotStatus[p->body.mode] = p->kind;
    gPlayerAbilityLatched = p->actionRequest.latched;
}

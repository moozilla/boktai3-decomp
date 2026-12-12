#include "global.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "engine/ram.h"

/* Copy from the player at the field's own width. Like GameState_WriteS16,
 * each store through a scalar pointer can alias the global save pointer. */
#define SaveField(field, value)                                                                    \
    ({                                                                                             \
        __typeof__(&gGameState->field) destination = &gGameState->field;                           \
        *destination = (value);                                                                    \
    })

void Player_SaveStateSnapshot(struct Player *p)
{
    s32 i;

    SaveField(positionX, p->position.x);
    SaveField(positionY, p->position.y);
    SaveField(positionZ, p->position.z);
    SaveField(facing, p->facing);
    SaveField(savedHeading, ((p->facing + 5) & 7) << 5);
    p->unk2D = gGameState->savedHeading;
    {
        s32 heading = gGameState->savedHeading;
        p->savedHeading = heading;
    }
    SaveField(form, p->actionMode);
    SaveField(savedTetherMode, p->tetherMode);
    if (p->actionMode == 6) {
        SaveField(alternateLife, p->life);
        SaveField(alternateEnergy, p->energy);
    } else {
        SaveField(life, p->life);
        SaveField(energy, p->energy);
    }
    SaveField(lifeMax, p->maxLife);
    SaveField(energyMax, p->maxEnergy);
    SaveField(statHundredths, p->statHundredths);
    SaveField(playerStatusValue, 0);
    gPlayerInteractionMode = p->sceneMode;
    gPlayerScriptState = p->unk536;
    gPlayerPassageState = p->active;
    for (i = 0; i < 2; i++)
        gPlayerInitialSlotValues[i] = p->scriptStatus[i];
    gPlayerSlotStatus[p->movementRequestBlocked] = p->kind;
    gPlayerAbilityLatched = p->actionRequest.latched;
}

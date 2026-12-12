#include "system/game_state/game_state.h"
void GameState_ClearSlots7A8FromScript(void);
void GameState_ClearChallengeCompletionFlags(void);
void GameState_ResetChallengeRecords(void);

static inline void Bike_ClearSetting(s16 *setting)
{
    *setting = 0;
}

static inline s16 *Bike_Part(enum BikePartSlot slot)
{
    return gGameState->bikeParts + slot;
}

static inline void Bike_FillGauge(u16 *charge)
{
    *charge = 2000;
}

static inline void Bike_SetUnlocks(u32 *parts, u32 flags)
{
    *parts = flags;
}

void SceneState_ResetRuntimeFields(void)
{
    Bike_ClearSetting(Bike_Part(BIKE_FRONT));
    Bike_ClearSetting(Bike_Part(BIKE_TIRE));
    Bike_ClearSetting(Bike_Part(BIKE_BODY));
    *Bike_Part(BIKE_SPECIAL) = -1;
    Bike_ClearSetting(&gGameState->bikeColor);
    Bike_ClearSetting(&gGameState->bikePoints);
    Bike_ClearSetting(&gGameState->bikeBattles);
    Bike_ClearSetting(&gGameState->bikeWins);
    Bike_ClearSetting(&gGameState->bikeLosses);
    Bike_ClearSetting(&gGameState->bikeDraws);
    Bike_ClearSetting(&gGameState->bikePaletteMode);
    Bike_FillGauge(&gGameState->bikeStartingEnergy);

    Bike_SetUnlocks(&gGameState->unlockedBikeParts[BIKE_FRONT], 1);
    Bike_SetUnlocks(&gGameState->unlockedBikeParts[BIKE_TIRE], 1);
    Bike_SetUnlocks(&gGameState->unlockedBikeParts[BIKE_BODY], 1);
    Bike_SetUnlocks(&gGameState->unlockedBikeParts[BIKE_SPECIAL], 0);
    Bike_SetValue(&gGameState->unlockedBikeColors, 1);
    Bike_SetUnlocks(&gGameState->unlockedBikeOptions, 0);
    GameState_ClearSlots7A8FromScript();
    GameState_ClearChallengeCompletionFlags();
    GameState_ResetChallengeRecords();
    gGameState->linkResultFlags = 0;
}

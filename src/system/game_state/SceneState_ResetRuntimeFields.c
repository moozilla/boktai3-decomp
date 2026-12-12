#include "system/game_state/game_state.h"
void GameState_ClearBikeOptions(void);
void GameState_ClearChallengeCompletionFlags(void);
void GameState_ResetCourseRecords(void);

void GameState_ResetBikeRecords(void)
{
    GameState_Store(bikeParts[BIKE_FRONT], 0);
    GameState_Store(bikeParts[BIKE_TIRE], 0);
    GameState_Store(bikeParts[BIKE_BODY], 0);
    GameState_Store(bikeParts[BIKE_SPECIAL], -1);
    GameState_Store(bikeColor, 0);
    GameState_Store(bikePoints, 0);
    GameState_Store(bikeBattles, 0);
    GameState_Store(bikeWins, 0);
    GameState_Store(bikeLosses, 0);
    GameState_Store(bikeDraws, 0);
    GameState_Store(bikePaletteMode, 0);
    GameState_Store(bikeStartingEnergy, 2000);

    GameState_Store(unlockedBikeParts[BIKE_FRONT], 1);
    GameState_Store(unlockedBikeParts[BIKE_TIRE], 1);
    GameState_Store(unlockedBikeParts[BIKE_BODY], 1);
    GameState_Store(unlockedBikeParts[BIKE_SPECIAL], 0);
    GameState_Store(unlockedBikeColors, 1);
    GameState_Store(unlockedBikeOptions, 0);
    GameState_ClearBikeOptions();
    GameState_ClearChallengeCompletionFlags();
    GameState_ResetCourseRecords();
    gGameState->linkResultFlags = 0;
}

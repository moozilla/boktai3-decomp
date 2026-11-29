#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"

struct WeatherState *Task_Create(u32, u32);
void Task_SetCallbacks(struct WeatherState *, void (*)(void), void (*)(void));
s32 Weather_Initialize(struct WeatherState *);
void Task_Kill(struct WeatherState *);
void Weather_Update(void);
void Weather_Destroy(void);

struct WeatherState *Weather_Create(void)
{
    struct WeatherState *weather;

    if (gWeatherState)
        return gWeatherState;
    weather = Task_Create(9, sizeof(struct WeatherState));
    if (weather) {
        Task_SetCallbacks(weather, Weather_Update, Weather_Destroy);
        if (Weather_Initialize(weather) < 0) {
            Task_Kill(weather);
            return NULL;
        }
    }
    return weather;
}

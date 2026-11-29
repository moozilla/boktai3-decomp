#include "objects/solar_stand/resource_station.h"
struct ResourceStationMessage {
    u32 unknown0;
    u16 *command;
};
s32 MessageQueue_GetMessagesById(u32, struct ResourceStationMessage **);
void ResourceStation_ReadDisplayCommands(struct ResourceStation *station)
{
    struct ResourceStationMessage *message;
    s32 count = MessageQueue_GetMessagesById(station->scriptHandle, &message);
    while (count-- > 0) {
        switch (*message->command) {
            case 0:
                station->digitsVisible = 1;
                break;
            case 1:
                station->digitsVisible = 0;
                break;
        }
        message++;
    }
}

#include "global.h"
#include "player/player.h"
u32 Player_IsActionAllowed(struct Player *p, u32 action)
{
    if (p->actionMode <= 1 || p->actionMode == PLAYER_MODE_SABATA) {
        if (action == 0 || action == 3 || action == 19 || action == 20 || action == 6)
            return 1;
        if (action == 4 && p->actionFourEnabled)
            return 1;
        return 0;
    } else if (p->actionMode == 5) {
        if (action == 0)
            return 1;
        return 0;
    } else {
        if (action == 0 || action == 4)
            return 1;
        return 0;
    }
}

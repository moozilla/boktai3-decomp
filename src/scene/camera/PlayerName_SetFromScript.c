#include "global.h"
#include "engine/engine.h"
#include "ui/title/name_entry.h"
u8 *PlayerName_GetBuffer(void);
const u8 *Script_ReadString(const u8 *pc);
/* Registry routine 0272: clears the 16-byte name buffer from PlayerName_GetBuffer and
   copies the string -n into it (at most 16 bytes), or writes the default
   four-character name (tentative: the player's name). */
void PlayerName_SetFromScript(void)
{
    u8 *name = PlayerName_GetBuffer();
    CpuFill32(0, name, 16);
    if (Script_SeekToKeyword('n')) {
        const u8 *text = Script_ReadString(Script_GetPc());
        if (text) {
            s32 i;
            for (i = 0; text[i] && i <= 15; i++)
                name[i] = text[i];
        }
    } else {
        name[0] = PLAYER_NAME_JANGO_JI >> 8;
        name[1] = PLAYER_NAME_JANGO_JI & 0xFF;
        name[2] = PLAYER_NAME_JANGO_SMALL_YA >> 8;
        name[3] = PLAYER_NAME_JANGO_SMALL_YA & 0xFF;
        name[4] = PLAYER_NAME_JANGO_N >> 8;
        name[5] = PLAYER_NAME_JANGO_N & 0xFF;
        name[6] = PLAYER_NAME_JANGO_GO >> 8;
        name[7] = PLAYER_NAME_JANGO_GO & 0xFF;
    }
}

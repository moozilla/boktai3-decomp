#include "link/wireless/wireless_text.h"

u16 *WirelessText_GetCharacterTable(void)
{
    return (u16 *)0x0203FC00;
}

u16 WirelessText_GetCharacterCode(u8 i)
{
    return WirelessText_GetCharacterTable()[i];
}

u8 WirelessText_FindCharacterIndex(u32 character)
{
    u16 code = character;
    u16 *table = WirelessText_GetCharacterTable();
    int i;
    for (i = 0; i < 256; i++) {
        if (table[i] == code) {
            return i;
        }
    }
    return 0;
}

void WirelessText_DecodeString(const u8 *source, u8 *destination, int count)
{
    int i = 0;
    while (i < count) {
        u16 code = WirelessText_GetCharacterCode(source[i]);
        if (code <= 127) {
            *destination++ = code;
        } else {
            destination[0] = code;
            destination[1] = code >> 8;
            destination += 2;
        }
        i++;
    }
    *destination = 0;
}

void WirelessText_EncodeString(const u8 *source, u8 *destination, int count)
{
    int i;
    for (i = 0; i < count && *source; i++) {
        u16 code;
        if ((s8)*source >= 0) {
            code = *source++;
        } else {
            code = source[0] | source[1] << 8;
            source += 2;
        }
        destination[i] = WirelessText_FindCharacterIndex(code);
    }

    while (i < count) {
        destination[i++] = 0;
    }

    destination[count] = 0;
}

void WirelessText_InitCharacterTableFromScript(void)
{
    void *script;
    u16 *table;
    int stringIndex;
    int characterCount;
    if (Script_SeekToKeyword('s')) {
        script = Script_GetPc();
    } else {
        script = 0;
    }
    if (!script) {
        return;
    }
    table = WirelessText_GetCharacterTable();
    characterCount = 0;
    for (stringIndex = 0; stringIndex < 5; stringIndex++) {
        const u8 *text = Text_LookupString(Script_ParseStringRef(script) + stringIndex);
        while (*text && characterCount != 256) {
            if ((s8)*text >= 0) {
                table[characterCount] = *text++;
            } else {
                table[characterCount] = text[1] << 8 | text[0];
                text += 2;
            }
            characterCount++;
        }
    }
    table[0] = 0;
}

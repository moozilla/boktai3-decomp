#include "ui/title/password.h"

int Text_CopyWithoutTags(u8 *dst, u8 *src, int limit)
{
    int tag = 0, count = 0;
    u32 c;
    while ((c = *src) != 0) {
        if ((s8)c >= 0) {
            u8 ascii = c;
            if (ascii == '<') {
                tag = 1;
            } else if (tag == 1 && ascii == '>') {
                tag = 0;
            } else if (!tag) {
                *dst++ = *src;
                if (++count >= limit) {
                    break;
                }
            }
            src++;
        } else {
            tag = 0;
            *dst = c;
            src++;
            dst++;
            if (++count >= limit) {
                break;
            }
            if (!*src) {
                break;
            }
            *dst++ = *src++;
            if (++count >= limit) {
                break;
            }
        }
    }
    return count;
}

/* Index (0-63) of the two-byte glyph FIRST, SECOND in a 64-entry password alphabet, or -1. */
s32 GlyphTable_FindPair(u8 *table, u32 first, u32 second)
{
    s32 i;
    for (i = 0; i < 64; i++, table += 2) {
        if (table[0] == first && table[1] == second)
            return i;
    }
    return -1;
}

/* Turn the 24 two-byte characters of the password into 6-bit codes; -1 on a character outside
 * the alphabet. */
s32 Password_EncodeSymbols(struct PasswordEntry *entry)
{
    u8 *in = entry->text;
    s32 k = 2;
    s32 i;
    for (i = 0; i <= 0x17; i++, in += k) {
        u32 first = in[0];
        u32 second = in[1];
        u32 code = GlyphTable_FindPair(entry->table, first, second);
        if (code > 0x3f)
            return -1;
        entry->codes[i] = code;
    }
    return 0;
}

int Password_ValidateNameGlyphs(struct PasswordEntry *entry)
{
    int i;
    for (i = 0; i < 5; i++) {
        if (entry->decoded.name[i] != 0) {
            int found = 0;
            int t;
            for (t = 0; t < 2; t++) {
                u8 *glyphs = Text_LookupString(Script_ParseStringRef((void *)entry->script) + t);
                for (; *glyphs; glyphs += 2) {
                    if (glyphs[1] == entry->decoded.name[i]) {
                        found = 1;
                        break;
                    }
                }
            }
            if (found == 0) {
                if (entry->decoded.name[i] != 0xFF)
                    return 1;
                entry->decoded.name[i] = 0xF0;
            }
        }
    }
    return 0;
}

int NameEntry_DecodeAndValidate(struct PasswordEntry *entry)
{
    struct EncodedAlternateRecordFields *decoded = &entry->decoded;
    u32 pos = 0;
    entry->checksum = EncodedRecord_ReadBits(entry->codes, &pos, 16, 6);
    EncodedRecord_ReadBits(entry->codes, &pos, 2, 6);
    entry->version = EncodedRecord_ReadBits(entry->codes, &pos, 3, 6);
    entry->key = EncodedRecord_ReadBits(entry->codes, &pos, 3, 6);
    if ((Crc_ComputeCcitt16(entry, 3, 24) & 65535) != entry->checksum)
        return -1;
    EncodedRecord_DecodeAlternateFields(decoded, entry->codes, entry->key);
    if (entry->version != 1)
        return -2;
    if (!entry->decoded.name[0] || Password_ValidateNameGlyphs(entry))
        return -3;
    return 0;
}

void Password_ApplyDecoded(struct PasswordEntry *entry, u8 *output)
{
    struct EncodedAlternateRecordFields *decoded = &entry->decoded;
    u8 *name = entry->decoded.name;
    u8 *out = output;
    int i = 0;
    while (i < 5 && *name) {
        if (*name == 240) {
            u8 *glyphs = Text_LookupString(Script_ParseStringRef((void *)entry->script));
            out[0] = glyphs[160];
            out[1] = glyphs[161];
        } else {
            out[0] = 128;
            out[1] = *name;
        }
        i++;
        out += 2;
        name++;
    }
    *out = 0;
    {
        u16 *field;
        field = &gGameState->values08[0];
        *field = 1;
        field = &gGameState->values08[1];
        *field = decoded->sessionValue;
        field = &gGameState->values08[2];
        *field = decoded->value660;
        field = &gGameState->values08[3];
        *field = decoded->value536;
    }
}

s32 Password_DecodeEntry(u8 *src, s32 tableRef, s32 script, u8 *output)
{
    struct PasswordEntry *entry = Heap_Alloc(sizeof(*entry));
    s32 result;
    if (entry)
        goto initialize;
    return -1;
invalidLength:
    result = -1;
    goto release;
initialize:
    Memory_Clear(entry, sizeof(*entry));
    entry->table = Text_LookupString(Script_ParseStringRef((void *)tableRef));
    entry->script = script;
    PASSWORD_REQUIRE(Text_CopyWithoutTags(entry->text, src, sizeof(entry->text)) == sizeof(entry->text),
                     goto invalidLength);
    result = Password_EncodeSymbols(entry);
    if (result < 0)
        goto release;
    result = NameEntry_DecodeAndValidate(entry);
    if (result < 0)
        goto release;
    Password_ApplyDecoded(entry, output);
release:
    Heap_Free(entry);
    return result;
}

void Password_DecodeWordList(void)
{
    u8 *alphabet, *nameGlyphs, *passwords;
    s32 i;
    PASSWORD_REQUIRE(Script_SeekToKeyword('c'), return);
    alphabet = Script_GetPc();
    PASSWORD_REQUIRE(Script_SeekToKeyword('n'), return);
    nameGlyphs = Script_GetPc();
    PASSWORD_REQUIRE(nameGlyphs != 0, return);
    PASSWORD_REQUIRE(Script_SeekToKeyword('d'), return);
    passwords = Script_GetPc();
    PASSWORD_REQUIRE(passwords != 0, return);
    i = 0;
    do {
        u8 *password = Text_LookupString(Script_ParseStringRef(passwords) + i);
        Password_DecodeEntry(password, (s32)alphabet, (s32)nameGlyphs, gGameState->playerName);
        i++;
    } while (i <= 0x1e49);
}

#include "link/encoded_records/encoded_record.h"
#include "engine/engine.h"
#include "engine/runtime.h"
#include "link/session/session_save.h"
/* EncodedRecord_EncodeAlternateFields: Packs game state and name into the alternate record format then applies seeded masking and writes its checksum */
s32 Div(s32, s32);
u32 Crc_ComputeCcitt16(const void *, u32, u32);
void EncodedRecord_EncodeAlternateFields(u8 *record)
{
    u32 bit;
    s32 skip;
    s32 random;
    s32 value;
    const u8 *name;
    u32 i;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    skip = (random >> 8) & 7;
    bit = 16;
    EncodedRecord_WriteBits(record, 0, &bit, 2, 6);
    EncodedRecord_WriteBits(record, 1, &bit, 3, 6);
    EncodedRecord_WriteBits(record, skip, &bit, 3, 6);
    EncodedRecord_WriteBits(record, gSessionState->region, &bit, 6, 6);
    EncodedRecord_WriteBits(record, gGameState->unk660, &bit, 3, 6);
    EncodedRecord_WriteBits(record, gGameState->unk662, &bit, 4, 6);
    EncodedRecord_WriteBits(record, gGameState->defeats.total >> 3, &bit, 8, 6);
    EncodedRecord_WriteBits(record, gGameState->unk664, &bit, 7, 6);
    EncodedRecord_WriteBits(record, gGameState->bikeBattles, &bit, 6, 6);
    EncodedRecord_WriteBits(record, 0, &bit, 6, 6);
    EncodedRecord_WriteBits(record, gGameState->solarEnergyTotal >> 12, &bit, 10, 6);
    EncodedRecord_WriteBits(record, gGameState->darkLoanTotal >> 8, &bit, 8, 6);
    EncodedRecord_WriteBits(record, Div(gGameState->unk614, 216000), &bit, 6, 6);
    EncodedRecord_WriteBits(record, gGameState->earnedTitleMask, &bit, 16, 6);
    name = gGameState->playerName;
    for (i = 0; i < 5 && *name; i++) {
        name++;
        if (*name == 0)
            break;
        EncodedRecord_WriteBits(record, *name, &bit, 8, 6);
        name++;
    }
    for (; i < 5; i++)
        EncodedRecord_WriteBits(record, 0, &bit, 8, 6);
    EncodedRecord_WriteBits(record, 0, &bit, 144 - bit, 6);
    EncodedRecord_XorRange(record, 4, 24, 0xB8E6E, skip, 63);
    value = Crc_ComputeCcitt16(record, 3, 24);
    bit = 0;
    EncodedRecord_WriteBits(record, value, &bit, 16, 6);
}

#include "global.h"
static u8 sEncodedRecordWeightOpenTag[12] = {0x3C, 0x57, 0x45, 0x49, 0x47, 0x48,
                                             0x54, 0x3E, 0,    0,    0,    0};
static u8 sEncodedRecordWeightCloseTag[12] = {0x3C, 0x2F, 0x57, 0x45, 0x49, 0x47,
                                              0x48, 0x54, 0x3E, 0,    0,    0};

void EncodedRecord_FormatRows(u8 *dst, const u8 *src, const u8 *map, u32 count)
{
    s32 row;
    s32 i;
    s32 j;
    const u8 *glyph = src;

    for (row = 0; row < 4; row++) {
        u8 *out = dst + (row << 8);

        for (i = 0; i < count; i++) {
            s32 code = *glyph++ << 1;

            if (code > 0x59) {
                for (j = 0; j < 8; j++)
                    *out++ = sEncodedRecordWeightOpenTag[j];
            }
            *out++ = map[code];
            *out++ = map[code + 1];
            if (code > 0x59) {
                for (j = 0; j < 9; j++)
                    *out++ = sEncodedRecordWeightCloseTag[j];
            }
        }
        *out++ = 0;
    }
}

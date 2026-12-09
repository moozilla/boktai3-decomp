#include "global.h"
#include "script/script_virtual_machine.h"

/* The resource archives (data/manifest.csv res_*, and the Script_ReadProcTable archive at
 * 08D5A85C). They follow this directory in the ROM's .data, as data objects of their own. */
extern u8 gUnk_08614DCC[]; /* anm */
extern u8 gUnk_08617084[]; /* map */
extern u8 gUnk_087C4C98[]; /* AE6C: HP terrain */
extern u8 gUnk_088223C4[]; /* 92B3 */
extern u8 gUnk_0883BDA8[]; /* ptn: tilesets */
extern u8 gUnk_089F8ED8[]; /* fnt: fonts */
extern u8 gUnk_08A2AF80[]; /* CEAA */
extern u8 gUnk_08A2D944[]; /* 98F5 */
extern u8 gUnk_08BDDE08[]; /* CB05 */
extern u8 gUnk_08D530DC[]; /* 9B1B */
extern u8 gUnk_08D5A85C[];

/* Sorted by key for Script_LookupArchive; ScriptProc_Start maps each archive's short type id
 * to its key. The zero entry ends the directory. */
struct ScriptArchiveEntry gScriptArchiveTable[] = {
    { 0x92255130, gUnk_08614DCC },
    { 0x9305D710, gUnk_088223C4 },
    { 0x9A654679, gUnk_08D530DC },
    { 0x9B052117, gUnk_08A2D944 },
    { 0xA7056D24, gUnk_089F8ED8 },
    { 0xA8D949BC, gUnk_08D5A85C },
    { 0xAF05AC2C, gUnk_087C4C98 },
    { 0xC305E53E, gUnk_08617084 },
    { 0xC8E55F29, gUnk_08BDDE08 },
    { 0xCEE54F2D, gUnk_0883BDA8 },
    { 0xCF050A4D, gUnk_08A2AF80 },
    { 0, NULL },
};

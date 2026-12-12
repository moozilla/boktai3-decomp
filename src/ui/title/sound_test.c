#include "ui/title/sound_test.h"
#include "gba/io_reg.h"
#include "engine/video/palette_pulse.h"
#include "ui/menu_parameters.h"
#include "engine/input.h"
#include "engine/video/render.h"

static inline s32 CountSoundEntries(const s16 *list)
{
    const s16 *cursor = list;
    s32 count = 0;
    s32 entry = *cursor;
    while (entry != -1) {
        cursor++;
        count++;
        entry = *cursor;
    }
    return count;
}
static s16 sSoundTestMusicSongs[] = {
    20,  22,  23,  25,  26,  28,  29,  31, 96, 32,  33,  37,  38,  39,  84, 40,  41,  44, 163,
    164, 167, 179, 56,  57,  58,  59,  60, 76, 77,  61,  62,  63,  64,  65, 66,  67,  68, 69,
    74,  70,  88,  73,  75,  81,  83,  89, 90, 92,  93,  80,  155, 152, 97, 153, 154, 87, 159,
    156, 157, 170, 169, 160, 161, 162, 1,  2,  150, 151, 172, 176, 177, 53, 50,  52,  55, 51,
    54,  9,   5,   6,   7,   3,   4,   8,  12, 10,  11,  13,  45,  72,  47, 46,  48,  49, -1};
static s16 sSoundTestEffectSongs[] = {
    224,  223,  220,  221,  222,  686,  299,  300,  301,  410,  402,  662,  660,  677,  266,  267,
    268,  906,  269,  270,  898,  280,  281,  263,  540,  359,  225,  227,  227,  226,  570,  571,
    572,  573,  574,  651,  629,  630,  201,  202,  653,  654,  354,  355,  403,  404,  199,  200,
    1453, 1454, 821,  208,  219,  236,  235,  203,  908,  901,  902,  204,  205,  213,  973,  974,
    975,  976,  353,  356,  357,  327,  503,  504,  505,  425,  426,  923,  1275, 1276, 1398, 506,
    507,  216,  292,  302,  230,  209,  680,  307,  308,  401,  312,  433,  492,  493,  1272, 1277,
    218,  210,  211,  682,  384,  385,  386,  494,  822,  637,  638,  639,  644,  645,  601,  427,
    428,  430,  431,  432,  135,  136,  137,  138,  139,  140,  141,  142,  143,  144,  145,  146,
    147,  148,  149,  995,  996,  997,  998,  999,  436,  437,  542,  1462, 1144, 917,  286,  287,
    542,  799,  800,  801,  802,  803,  318,  529,  316,  455,  456,  457,  458,  459,  460,  461,
    462,  463,  464,  935,  936,  937,  938,  939,  940,  941,  942,  931,  932,  933,  930,  959,
    960,  961,  962,  963,  964,  969,  966,  967,  968,  965,  971,  972,  970,  412,  981,  982,
    983,  411,  985,  212,  237,  238,  215,  229,  214,  242,  239,  240,  241,  298,  669,  685,
    228,  234,  264,  232,  246,  247,  265,  248,  253,  254,  255,  256,  257,  258,  259,  260,
    289,  358,  405,  274,  275,  276,  277,  361,  362,  363,  364,  365,  366,  367,  368,  399,
    400,  482,  389,  390,  391,  392,  393,  394,  395,  397,  398,  185,  186,  187,  318,  188,
    189,  190,  191,  192,  193,  194,  195,  196,  1451, 434,  435,  625,  626,  471,  472,  473,
    476,  477,  478,  475,  479,  480,  481,  470,  483,  484,  485,  511,  1301, 1322, 1302, 1323,
    1303, 1304, 1305, 1325, 1306, 1326, 1307, 1324, 1308, 1327, 1309, 1321, 1310, 1311, 1312, 1328,
    1313, 1314, 1315, 838,  839,  840,  841,  842,  844,  845,  849,  850,  851,  846,  848,  852,
    1336, 1337, 985,  994,  1134, 1138, 131,  986,  987,  988,  989,  991,  515,  514,  516,  569,
    836,  510,  1480, 1481, 1482, 436,  437,  438,  440,  441,  442,  443,  444,  445,  446,  447,
    448,  449,  950,  951,  952,  953,  954,  955,  956,  1021, 1029, 1381, 1382, 1383, 1384, 1385,
    1386, 1387, 1388, 1390, 1391, 1392, 1393, 1394, 1395, 1396, 1397, 1399, 1380, 549,  1411, 1412,
    1413, 1414, 1415, 1416, 1417, 1418, 1419, 1420, 1421, 1422, 1423, 1424, 1425, 1426, 1427, 1430,
    1431, 1432, 1243, 1244, 1245, 1131, 1132, 1109, 1247, 608,  249,  250,  294,  407,  832,  831,
    7,    251,  252,  245,  243,  244,  297,  490,  491,  271,  272,  273,  291,  387,  623,  668,
    290,  285,  696,  657,  658,  659,  282,  283,  284,  206,  207,  655,  388,  322,  323,  326,
    337,  347,  336,  330,  310,  348,  329,  341,  338,  339,  340,  320,  321,  339,  332,  333,
    424,  806,  531,  546,  344,  345,  609,  649,  650,  415,  416,  567,  681,  547,  350,  408,
    409,  351,  352,  815,  612,  641,  453,  451,  454,  452,  882,  883,  1452, 867,  868,  1291,
    1292, 1293, 1133, 1294, 1295, 1296, 1297, 1300, 1298, 1299, 1139, 1135, 1141, 1142, 1143, 1147,
    1148, 1149, 1150, 101,  103,  104,  105,  106,  1104, 1108, -1};
static s16 sSoundTestVoiceSongs[] = {
    700,  708,  709,  710,  711,  296,  776,  231,  773,  771,  1268, 1269, 1270, 1271, 1274, 1278,
    1268, 1014, 1340, 1400, 1470, 1136, 288,  349,  761,  762,  1249, 1250, 1251, 1252, 1253, 1254,
    1255, 1256, 1460, 706,  707,  853,  854,  857,  858,  859,  860,  861,  888,  889,  890,  886,
    887,  1331, 1332, 1333, 1334, 1231, 1232, 1233, 1234, 1235, 1236, 1237, 1238, 1239, 740,  742,
    743,  745,  747,  1341, 1342, 1343, 1344, 1346, 1347, 1348, 1349, 1401, 1402, 1408, 1409, 1350,
    699,  712,  713,  714,  715,  957,  958,  1351, 1352, 1353, 1354, 1361, 1362, 1363, 1364, 1365,
    1366, 1367, 1368, 1369, 1370, 1371, 1372, 1373, 1374, 1375, 1376, 1241, 1242, 1246, 1261, 1262,
    1263, 1264, 1265, 1266, 1013, 1140, 1463, 1221, 1222, 1223, 1211, 1212, 1213, 1214, 790,  791,
    795,  739,  754,  755,  729,  730,  727,  756,  757,  733,  734,  735,  736,  737,  1201, 1202,
    758,  789,  704,  705,  618,  619,  -1,   0};

// Count entries in each of the three sound-test categories.

void SoundTest_CountEntries(struct SoundTest *p)
{
    p->firstCategoryCount = CountSoundEntries(sSoundTestMusicSongs);
    p->secondCategoryCount = CountSoundEntries(sSoundTestEffectSongs);
    p->thirdCategoryCount = CountSoundEntries(sSoundTestVoiceSongs);
}

// Show the selected category categoryLabel and its cursor.

void SoundTest_ShowCategory(struct SoundTest *p)
{
    AnimSprite_Show(&p->cursor);
    Anim_LoadKeyframe(&p->categoryLabel, &p->digitsResource, (u16)(p->selection + 47), 0);
    p->categoryLabel.flags &= ~1;
}

static inline void MoveCategoryCursor(struct AnimSprite *s, s32 selection)
{
    s->position.y = (selection + 1) * 32;
}

// Move the category cursor and refresh the category categoryLabel.

void SoundTest_MoveCategoryCursor(struct SoundTest *p)
{
    MoveCategoryCursor(&p->cursor, p->selection);
    Anim_LoadKeyframe(&p->categoryLabel, &p->digitsResource, (u16)(p->selection + 47), 0);
    p->categoryLabel.flags &= ~1;
}

// Refresh the selected sound-test entry's text categoryLabel.

void SoundTest_DrawTrackName(struct SoundTest *p)
{
    const u8 *text;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    text =
        Text_LookupString(Script_ParseStringRef(gSoundTestParameters.text) + p->firstCategoryIndex);
    Menu_EraseRect(10, 4, 16, 2);
    Menu_DrawText(10, 4, text);
}

// Display the first three-digit value, least significant digit first.

void SoundTest_DrawSecondCategoryIndex(struct SoundTest *p)
{
    s32 value = p->secondCategoryIndex, i;
    for (i = 0; i < 3; i++) {
        Anim_LoadKeyframe(&p->secondCategoryDigits[2 - i], &p->digitsResource, (u16)Mod(value, 10),
                          0);
        p->secondCategoryDigits[2 - i].flags &= ~1;
        value = Div(value, 10);
    }
}

// Display the second three-digit value, least significant digit first.

void SoundTest_DrawThirdCategoryIndex(struct SoundTest *p)
{
    s32 value = p->thirdCategoryIndex, i;
    for (i = 0; i < 3; i++) {
        Anim_LoadKeyframe(&p->thirdCategoryDigits[2 - i], &p->digitsResource, (u16)Mod(value, 10),
                          0);
        p->thirdCategoryDigits[2 - i].flags &= ~1;
        value = Div(value, 10);
    }
}

// Play the selected sound, stopping the previous sound in that category.

void SoundTest_PlaySelection(struct SoundTest *p)
{
    switch (p->selection) {
        case 0:
            if (Sound_IsSongPlaying(sSoundTestMusicSongs[p->lastFirstIndex]))
                Sound_StopSong(sSoundTestMusicSongs[p->lastFirstIndex]);
            Sound_PlaySong(sSoundTestMusicSongs[p->firstCategoryIndex]);
            p->lastFirstIndex = p->firstCategoryIndex;
            break;
        case 1:
            if (Sound_IsSongPlaying(sSoundTestEffectSongs[p->lastSecondIndex]))
                Sound_StopSong(sSoundTestEffectSongs[p->lastSecondIndex]);
            Sound_PlaySong(sSoundTestEffectSongs[p->secondCategoryIndex]);
            p->lastSecondIndex = p->secondCategoryIndex;
            break;
        case 2:
            if (Sound_IsSongPlaying(sSoundTestVoiceSongs[p->lastThirdIndex]))
                Sound_StopSong(sSoundTestVoiceSongs[p->lastThirdIndex]);
            Sound_PlaySong(sSoundTestVoiceSongs[p->thirdCategoryIndex]);
            p->lastThirdIndex = p->thirdCategoryIndex;
            break;
    }
    Anim_SetKeyframes(&p->playbackIndicators[p->selection], &p->digitsResource, 0, 1, 0);
}

// Stop the selected preview, or signal that all categories are already silent.

s32 SoundTest_StopSelection(struct SoundTest *p)
{
    if (!Sound_IsSongPlaying(sSoundTestMusicSongs[p->lastFirstIndex]) &&
        !Sound_IsSongPlaying(sSoundTestEffectSongs[p->lastSecondIndex]) &&
        !Sound_IsSongPlaying(sSoundTestVoiceSongs[p->lastThirdIndex])) {
        p->playbackIndicators[0].flags |= 1;
        p->playbackIndicators[1].flags |= 1;
        p->playbackIndicators[2].flags |= 1;
        Sound_PlaySong(222);
        return 1;
    }
    switch (p->selection) {
        case 0:
            Sound_StopSong((u16)sSoundTestMusicSongs[p->lastFirstIndex]);
            break;
        case 1:
            Sound_StopSong((u16)sSoundTestEffectSongs[p->lastSecondIndex]);
            break;
        case 2:
            Sound_StopSong((u16)sSoundTestVoiceSongs[p->lastThirdIndex]);
            break;
        default:
            return 0;
    }
    p->playbackIndicators[p->selection].flags |= 1;
    return 0;
}

// Move to the previous sound in the selected category, wrapping at its ends.

void SoundTest_SelectPrevious(struct SoundTest *p)
{
    switch (p->selection) {
        case 0:
            if (--p->firstCategoryIndex < 0)
                p->firstCategoryIndex = p->firstCategoryCount - 1;
            SoundTest_DrawTrackName(p);
            break;
        case 1:
            if (--p->secondCategoryIndex < 0)
                p->secondCategoryIndex = p->secondCategoryCount - 1;
            SoundTest_DrawSecondCategoryIndex(p);
            break;
        case 2:
            if (--p->thirdCategoryIndex < 0)
                p->thirdCategoryIndex = p->thirdCategoryCount - 1;
            SoundTest_DrawThirdCategoryIndex(p);
            break;
    }
    Sound_PlaySong(0x37d);
}

// Move to the next sound in the selected category, wrapping at its ends.

void SoundTest_SelectNext(struct SoundTest *p)
{
    switch (p->selection) {
        case 0:
            if (++p->firstCategoryIndex >= p->firstCategoryCount)
                p->firstCategoryIndex = 0;
            SoundTest_DrawTrackName(p);
            break;
        case 1:
            if (++p->secondCategoryIndex >= p->secondCategoryCount)
                p->secondCategoryIndex = 0;
            SoundTest_DrawSecondCategoryIndex(p);
            break;
        case 2:
            if (++p->thirdCategoryIndex >= p->thirdCategoryCount)
                p->thirdCategoryIndex = 0;
            SoundTest_DrawThirdCategoryIndex(p);
            break;
    }
    Sound_PlaySong(0x37d);
}

// Advance each category's indicator animation while its song plays.

void SoundTest_UpdatePlaybackIndicators(struct SoundTest *p)
{
    s32 i;
    for (i = 0; i <= 2; i++) {
        const s16 *table;
        s32 index;
        struct AnimSprite *s = &p->playbackIndicators[i];
        switch (i) {
            case 0:
                table = sSoundTestMusicSongs;
                index = p->lastFirstIndex;
                break;
            case 1:
                table = sSoundTestEffectSongs;
                index = p->lastSecondIndex;
                break;
            case 2:
                table = sSoundTestVoiceSongs;
                index = p->lastThirdIndex;
                break;
            default:
                return;
        }
        if (Sound_IsSongPlaying(table[index])) {
            s->flags &= ~1;
            Anim_Step(s, &p->digitsResource);
        } else if (!(s->flags & 1)) {
            s->mode = 2;
            if (Anim_Step(s, &p->digitsResource))
                s->flags |= 1;
        }
    }
}

// Handle sound-test controls, accelerating held left/right, and the exit fade.

void SoundTest_Update(struct SoundTest *p)
{
    s32 direction, interval;
    switch (p->state) {
        case 0:
            if ((gPadState[0].pressed & B_BUTTON) && SoundTest_StopSelection(p)) {
                Menu_StartFadeOut(p->fadeShift);
                p->state = 1;
                p->exitFlag = 0;
                Sound_PlaySong(222);
                break;
            }
            SoundTest_UpdatePlaybackIndicators(p);
            if (gPadState[0].pressed & A_BUTTON)
                SoundTest_PlaySelection(p);
            if (gPadState[0].pressed & DPAD_UP) {
                if (--p->selection < 0)
                    p->selection = 2;
                SoundTest_MoveCategoryCursor(p);
                Sound_PlaySong(0x37c);
            } else if (gPadState[0].pressed & DPAD_DOWN) {
                if (++p->selection > 2)
                    p->selection = 0;
                SoundTest_MoveCategoryCursor(p);
                Sound_PlaySong(0x37c);
            }
            direction = 0;
            interval = 5;
            if (gPadState[0].pressed & DPAD_LEFT)
                direction = 1;
            else if (gPadState[0].pressed & DPAD_RIGHT)
                direction = 2;
            else if (gPadState[0].held & (DPAD_LEFT | DPAD_RIGHT)) {
                if (++p->repeatTimer > 14) {
                    if (p->repeatTimer > 199)
                        interval = 2;
                    if (Mod(p->repeatTimer, interval) == 0) {
                        if (gPadState[0].held & DPAD_LEFT)
                            direction = 1;
                        else
                            direction = 2;
                    }
                }
            } else
                p->repeatTimer = 0;
            if (direction == 1)
                SoundTest_SelectPrevious(p);
            else if (direction == 2)
                SoundTest_SelectNext(p);
            Palette_UpdateHighlightPulse(&p->palette[12], p->pulseState);
            break;
        case 1:
            if (p->exitTimer > (1 << p->fadeShift)) {
                if (!p->exitFlag)
                    Script_Call(gSoundTestParameters.confirmProc, 0);
                Task_Kill(p);
            }
            p->exitTimer++;
            break;
        case 2:
            break;
    }
}

// Release every sprite used by the sound-test menu.

void SoundTest_Destroy(struct SoundTest *p)
{
    s32 i;
    Bg_DisableDisplay(DISPCNT_MODE_3);
    p->cursor.flags |= 1;
    p->panel.flags |= 1;
    p->background.flags |= 1;
    for (i = 0; i < 3; i++) {
        Anim_Remove(&p->playbackIndicators[i]);
        Anim_Remove(&p->secondCategoryDigits[i]);
        Anim_Remove(&p->thirdCategoryDigits[i]);
    }
    Anim_Remove(&p->cursor);
    Anim_Remove(&p->panel);
    Anim_Remove(&p->categoryLabel);
    Anim_Remove(&p->background);
}

static inline void ClearPosition(struct ContactPosition *pos)
{
    CpuFill32(0, pos, sizeof(*pos));
}

// Load sound-test assets and initialize its category playbackIndicators, counters and palette.

s32 SoundTest_Initialize(struct SoundTest *p)
{
    struct ContactPosition pos;
    void *asset;
    void *background;
    s32 option, i;
    ClearPosition(&pos);
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    background = ScriptProc_Start(0xc091, 0x3536);
    option = 10;
    Bg_SetupLayers(2, 0, background, 0, 0, 1, &option);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    CpuSet(((struct SoundTestPalette *)ScriptProc_Start(0x92b3, 0x204))->colors, gBgPaletteBuffer,
           256);
    asset = ScriptProc_Start(0xcb05, 0xe2ab);
    ResourceHeader_Relocate(&p->backgroundResource, asset);
    p->digitsResource = p->backgroundResource;
    AnimSprite_InitLinked(&p->background, &p->backgroundResource, 59, 16, 0, 0, 0, 0);
    ResourceHeader_Relocate(&p->labelResource, asset);
    AnimSprite_InitLinked(&p->categoryLabel, &p->labelResource, 47, 16, 0, 0, 0, 0);
    for (i = 0; i < 3; i++) {
        AnimSprite_InitLinked(&p->playbackIndicators[i], &p->digitsResource, 43, 48, 1, 0, 60,
                              &pos);
        p->playbackIndicators[i].flags |= 1;
        pos.y += 32;
    }
    pos.x = 184;
    pos.y = 64;
    for (i = 0; i < 3; i++) {
        AnimSprite_InitLinked(&p->secondCategoryDigits[i], &p->digitsResource, 0, 48, 0, 0, 60,
                              &pos);
        p->secondCategoryDigits[i].flags |= 1;
        pos.x += 8;
    }
    pos.x = 184;
    pos.y = 96;
    for (i = 0; i < 3; i++) {
        AnimSprite_InitLinked(&p->thirdCategoryDigits[i], &p->digitsResource, 0, 48, 0, 0, 60,
                              &pos);
        p->thirdCategoryDigits[i].flags |= 1;
        pos.x += 8;
    }
    asset = ScriptProc_Start(0xcb05, 0x530d);
    ResourceHeader_Relocate(&p->panelResource, asset);
    AnimSprite_InitLinked(&p->panel, &p->panelResource, 139, 16, 0, 0, 0, 0);
    ResourceHeader_Relocate(&p->cursorResource, asset);
    AnimSprite_InitLinked(&p->cursor, &p->cursorResource, 71, 16, 0, 0, 0, 0);
    p->savedPalette = p->cursor.palette;
    CpuSet(p->savedPalette, p->palette, 16);
    p->cursor.palette = p->palette;
    p->selection = 0;
    p->fadeShift = 3;
    Menu_StartFadeIn(3);
    SoundTest_CountEntries(p);
    SoundTest_ShowCategory(p);
    SoundTest_MoveCategoryCursor(p);
    SoundTest_DrawTrackName(p);
    SoundTest_DrawSecondCategoryIndex(p);
    SoundTest_DrawThirdCategoryIndex(p);
    return 0;
}

void SoundTest_ConfigureFromScript(void)
{
    if (Script_SeekToKeyword(0x72))
        gSoundTestParameters.text = Script_GetPc();
    if (Script_SeekToKeyword(0x63))
        gSoundTestParameters.confirmProc = Script_GetValue();
}

void *SoundTest_Create(void)
{
    void *r = Task_Create(0xb, sizeof(struct SoundTest));
    if (r != 0) {
        Task_SetCallbacks(r, SoundTest_Update, SoundTest_Destroy);
        if (SoundTest_Initialize(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}

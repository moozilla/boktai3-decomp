#include "global.h"
#include "ui/books/bestiary_display.h"

extern const s16 gSineTable[];
void DisplayAnimation_SetFlags(void *, u32);
void DisplayAnimation_ClearFlags(void *, u32);
void PaletteTransition_Restart(void *);
void Dir_Decompose(s32, u8 *, u8 *, u32);
void DisplayAnimation_SetEntry(void *, u32, u32, u32, u32, u32, u32);
void DisplayAnimation_UpdatePlayback(void *);
void DisplayEntry_SetAnim(void *, s32);

void BestiaryDisplay_CreateEntryAnimations(struct BestiaryDisplay *);
void BestiaryDisplay_UpdateAnimations(struct BestiaryDisplay *);
void SceneDisplay_InitCurrentAnimation(struct BestiaryDisplay *);
/* Handlers whose units still use their own view of the display. */
void BestiaryDisplay_UpdatePalettePulse();
void PaletteTransition_InitDisplays();
void PaletteTransition_InitializeChainDisplays();
void PaletteTransition_ResetBuffers();
void PaletteTransition_UpdateBlink();
void PaletteTransition_UpdateChainWave();
void PaletteTransition_UpdateFade();
void PaletteTransition_UpdateOutIn();
void PaletteTransition_UpdateWobble();
void SceneDisplay_UpdateHopAnimation();

/* Display configuration per bestiary entry (.data 086126E0). */
struct BestiaryDisplayConfig gBestiaryDisplayConfigs[] = {
    {0x7E7D, 0x5184, 1, 7, 1, 443, 0, 0, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 0 */
    {0x7E7D, 0x5184, 1, 7, 1, 442, 0, 0, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 1 */
    {0x7E7D, 0x5184, 1, 12, 1, 445, 0, 0, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 2 */
    {0x7E7D, 0x5184, 1, 3, 1, 441, 5, 0, NULL, NULL, 0, 12, 10, 32, {0x00, 0x00, 0x20, 0x20}, 0}, /* 3 */
    {0x528F, 0xB6EE, 1, 3, 1, 200, 5, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x04, 0x32, 0x32}, 0}, /* 4 */
    {0x528F, 0xB6EE, 1, 3, 1, 201, 5, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x04, 0x32, 0x32}, 0}, /* 5 */
    {0x9506, 0x62C7, 1, 1, 1, 244, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 6 */
    {0x9506, 0x62C7, 1, 1, 1, 246, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 7 */
    {0x9506, 0x62C7, 1, 1, 1, 245, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 8 */
    {0xDA6D, 0x5BB7, 1, 0, 1, 722, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 9 */
    {0xDA6D, 0x5BB7, 1, 0, 1, 723, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 10 */
    {0x5A6E, 0x7B03, 1, 0, 1, 459, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 11 */
    {0x5A6E, 0x7B03, 1, 0, 1, 460, 5, 2, NULL, NULL, 0, 0, 10, 32, {0x00, 0x10, 0x20, 0x20}, 1}, /* 12 */
    {0xD636, 0xC102, 1, 0, 1, 554, 12, 4, PaletteTransition_InitializeChainDisplays, PaletteTransition_UpdateChainWave, 0, 0, 0, 0, {0x00, 0x10, 0x40, 0x40}, 0}, /* 13 */
    {0xD635, 0xF6E7, 1, 3, 1, 627, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 14 */
    {0xD635, 0xF6E7, 1, 3, 1, 630, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 15 */
    {0xD635, 0xF6E7, 1, 3, 1, 628, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 16 */
    {0xD635, 0xF6E7, 1, 3, 1, 629, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 17 */
    {0xD638, 0x99DD, 1, 0, 1, 298, 0, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x00, 0x00}, 0}, /* 18 */
    {0xD291, 0xDCEB, 1, 0, 1, 584, 0, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x00, 0x00}, 0}, /* 19 */
    {0x9247, 0x1DF8, 1, 8, 1, 403, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 20 */
    {0x9247, 0x1DF8, 1, 8, 1, 404, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 21 */
    {0x9247, 0x1DF8, 1, 8, 1, 405, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 22 */
    {0x48DE, 0xA4B2, 1, 1, 1, 35, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 23 */
    {0x48DE, 0xA4B2, 1, 1, 1, 36, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 24 */
    {0x48DE, 0xA4B2, 1, 1, 1, 37, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 25 */
    {0x3DB6, 0x0000, 2, 2, 1, 795, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 26 */
    {0x3DB6, 0x0000, 2, 2, 1, 797, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x00, 0x40, 0x40}, 1}, /* 27 */
    {0x7E82, 0xFA45, 1, 0, 1, 549, 5, 0, NULL, NULL, 0, 10, 0, 0, {0x00, 0x10, 0x20, 0x20}, 0}, /* 28 */
    {0x7E82, 0xFA45, 1, 3, 1, 551, 5, 0, NULL, NULL, 0, 12, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 29 */
    {0x7E7D, 0x5184, 1, 9, 1, 444, 0, 0, NULL, NULL, 0, 10, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 30 */
    {0x7E7D, 0x5184, 1, 0, 1, 439, 0, 0, NULL, NULL, 0, 6, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 31 */
    {0x7E7D, 0x5184, 1, 24, 1, 453, 0, 0, NULL, NULL, 0, 20, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 32 */
    {0x7E7D, 0x5184, 1, 27, 1, 452, 2, 0, NULL, NULL, 10, 0, 10, 32, {0xF0, 0x10, 0x40, 0x40}, 0}, /* 33 */
    {0x7E7D, 0x5184, 1, 21, 1, 447, 2, 0, NULL, NULL, 4, 8, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 34 */
    {0x7E7D, 0x5184, 1, 18, 1, 446, 2, 0, NULL, NULL, 4, 8, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 35 */
    {0x7E7D, 0x5184, 1, 15, 1, 449, 2, 0, NULL, NULL, 4, 8, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 36 */
    {0xAE52, 0x0000, 2, 6, 1, 316, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 37 */
    {0xAE52, 0x0000, 2, 8, 1, 316, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 38 */
    {0xAE52, 0x0000, 2, 10, 1, 316, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 39 */
    {0xAE52, 0x0000, 2, 6, 1, 328, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 40 */
    {0xAE52, 0x0000, 2, 8, 1, 328, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 41 */
    {0xAE52, 0x0000, 2, 10, 1, 328, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 42 */
    {0xAE52, 0x0000, 2, 6, 1, 321, 5, 0, NULL, NULL, 0, 16, 0, 0, {0x00, 0x01, 0x40, 0x40}, 1}, /* 43 */
    {0x5290, 0x1E38, 1, 1, 1, 637, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x04, 0x40, 0x40}, 1}, /* 44 */
    {0x5290, 0x1E38, 1, 1, 1, 638, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x04, 0x40, 0x40}, 1}, /* 45 */
    {0x5290, 0x1E38, 1, 1, 1, 640, 5, 0, NULL, NULL, 0, 8, 0, 0, {0x00, 0x04, 0x40, 0x40}, 1}, /* 46 */
    {0x3876, 0x9AF2, 1, 1, 1, 772, 6, 4, SceneDisplay_InitCurrentAnimation, SceneDisplay_UpdateHopAnimation, 0, 16, 0, 0, {0x00, 0x04, 0x40, 0x40}, 1}, /* 47 */
    {0x5291, 0x3F72, 1, 0, 1, 701, 0, 2, NULL, NULL, 0, -4, 8, 40, {0x00, 0x24, 0x20, 0x20}, 1}, /* 48 */
    {0x5291, 0x3F72, 1, 0, 1, 701, 4, 2, NULL, NULL, 0, -4, 8, 40, {0x00, 0x24, 0x20, 0x20}, 1}, /* 49 */
    {0x5291, 0x3F72, 1, 1, 1, 701, 3, 2, NULL, NULL, 0, 8, 10, 40, {0x00, 0x18, 0x20, 0x20}, 1}, /* 50 */
    {0x5291, 0x3F72, 1, 1, 1, 701, 4, 2, NULL, NULL, 0, 0, 10, 40, {0x00, 0x20, 0x20, 0x20}, 1}, /* 51 */
    {0x761E, 0x0000, 2, 62, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 52 */
    {0x761E, 0x0000, 2, 62, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 53 */
    {0x761E, 0x0000, 2, 2, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 54 */
    {0x761E, 0x0000, 2, 182, 1, 527, 5, 0, PaletteTransition_ResetBuffers, BestiaryDisplay_UpdatePalettePulse, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 55 */
    {0x761E, 0x0000, 2, 122, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 56 */
    {0x761E, 0x0000, 2, 182, 1, 527, 5, 0, PaletteTransition_ResetBuffers, BestiaryDisplay_UpdatePalettePulse, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 57 */
    {0x761E, 0x0000, 2, 122, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 58 */
    {0x761E, 0x0000, 2, 182, 1, 527, 5, 0, PaletteTransition_ResetBuffers, BestiaryDisplay_UpdatePalettePulse, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 59 */
    {0x761E, 0x0000, 2, 2, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 60 */
    {0x761E, 0x0000, 2, 182, 1, 527, 5, 0, PaletteTransition_ResetBuffers, BestiaryDisplay_UpdatePalettePulse, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 61 */
    {0x761E, 0x0000, 2, 2, 1, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateFade, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 62 */
    {0x761E, 0x0000, 2, 182, 1, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateFade, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 63 */
    {0x761E, 0x0000, 2, 2, 1, 527, 5, 0, PaletteTransition_ResetBuffers, NULL, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 64 */
    {0x546B, 0x0000, 2, 59, 1, 0, 0, 4, PaletteTransition_InitDisplays, PaletteTransition_UpdateWobble, 0, -8, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 65 */
    {0x7E7D, 0x5184, 1, 31, 1, 451, 2, 0, NULL, NULL, 20, -16, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 66 */
    {0x7E7D, 0x5184, 1, 35, 1, 451, 2, 0, NULL, NULL, 0, 16, 10, 32, {0x00, 0x10, 0x20, 0x20}, 0}, /* 67 */
    {0xD28E, 0x9607, 1, 0, 1, 140, 12, 2, NULL, NULL, 0, -8, 20, 32, {0x00, 0x18, 0x20, 0x20}, 1}, /* 68 */
    {0xD28E, 0x9607, 1, 0, 1, 141, 12, 2, NULL, NULL, 0, -8, 20, 32, {0x00, 0x18, 0x20, 0x20}, 1}, /* 69 */
    {0xD28E, 0x9607, 1, 0, 1, 142, 12, 2, NULL, NULL, 0, -8, 20, 32, {0x00, 0x18, 0x20, 0x20}, 1}, /* 70 */
    {0xB96C, 0xA929, 1, 1, 1, 208, 5, 4, NULL, PaletteTransition_UpdateBlink, 0, 8, 0, 0, {0x00, 0x08, 0x20, 0x20}, 0}, /* 71 */
    {0xB96C, 0xA929, 1, 1, 1, 209, 5, 4, NULL, PaletteTransition_UpdateBlink, 0, 8, 0, 0, {0x00, 0x08, 0x20, 0x20}, 0}, /* 72 */
    {0xB96C, 0xA929, 1, 1, 1, 206, 5, 4, NULL, PaletteTransition_UpdateBlink, 0, 8, 0, 0, {0x00, 0x08, 0x20, 0x20}, 0}, /* 73 */
    {0xB96C, 0xA929, 1, 1, 1, 205, 5, 4, NULL, PaletteTransition_UpdateBlink, 0, 8, 0, 0, {0x00, 0x08, 0x20, 0x20}, 0}, /* 74 */
    {0xD637, 0x29FB, 1, 0, 1, 491, 12, 2, NULL, NULL, 0, 0, 20, 32, {0x00, 0x18, 0x40, 0x40}, 1}, /* 75 */
    {0xD637, 0x29FB, 1, 0, 1, 492, 12, 2, NULL, NULL, 0, 0, 20, 32, {0x00, 0x18, 0x40, 0x40}, 1}, /* 76 */
    {0xF761, 0x0000, 2, 0, 1, 0, 12, 3, NULL, NULL, 0, 30, 8, 32, {0x00, 0x08, 0x40, 0x40}, 2}, /* 77 */
    {0xF771, 0x0000, 2, 0, 1, 0, 1, 3, NULL, NULL, 4, 16, 8, 32, {0x00, 0x10, 0x40, 0x40}, 2}, /* 78 */
    {0xDE23, 0x0000, 2, 249, 1, 52, 12, 0, NULL, NULL, 0, 16, 8, 32, {0x00, 0x00, 0x40, 0x40}, 1}, /* 79 */
    {0x4147, 0xC5E2, 1, 2, 1, 0, 0, 5, BestiaryDisplay_CreateEntryAnimations, BestiaryDisplay_UpdateAnimations, 0, 15, 8, 32, {0x00, 0x10, 0x40, 0x40}, 2}, /* 80 */
    {0xFB81, 0x0000, 2, 2, 1, 0, 12, 3, NULL, NULL, 4, 16, 8, 32, {0x00, 0x08, 0x40, 0x40}, 1}, /* 81 */
    {0xB3DE, 0x0000, 2, 2, 1, 0, 0, 3, NULL, NULL, 0, -6, 8, 32, {0x00, 0x00, 0x00, 0x00}, 0}, /* 82 */
    {0xDE23, 0x0000, 2, 5, 1, 42, 12, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 83 */
    {0x97D3, 0xC6A0, 1, 0, 1, 0, 12, 3, NULL, NULL, 0, 0, 8, 32, {0x00, 0x08, 0x40, 0x40}, 1}, /* 84 */
    {0xDE23, 0x0000, 2, 249, 1, 52, 12, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 85 */
    {0xDFDE, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 86 */
    {0xDFEE, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 87 */
    {0x1778, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 8, 24, 0, 0, {0xFE, 0xFD, 0x40, 0x40}, 2}, /* 88 */
    {0xE02E, 0x0000, 2, 7, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 89 */
    {0x2499, 0x3D95, 1, 36, 1, 648, 12, 4, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 90 */
    {0xE01E, 0x0000, 2, 7, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 91 */
    {0xDFFE, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 92 */
    {0xDFCE, 0x0000, 2, 7, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 93 */
    {0xDE23, 0x0000, 2, 362, 1, 57, 12, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 94 */
    {0xDE23, 0x0000, 2, 159, 1, 51, 12, 0, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 95 */
    {0x35E3, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 96 */
    {0xE00E, 0x0000, 2, 7, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 97 */
    {0xE2FE, 0x0000, 2, 5, 1, 0, 5, 1, NULL, NULL, 0, 0, 0, 0, {0x00, 0x02, 0x40, 0x40}, 1}, /* 98 */
    {0xE2DE, 0x0000, 2, 4, 1, 0, 12, 3, NULL, NULL, 0, 0, 8, 32, {0x00, 0x08, 0x40, 0x40}, 1}, /* 99 */
    {0x761E, 0x0000, 2, 20, 3, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateOutIn, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 100 */
    {0x761E, 0x0000, 2, 140, 3, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateOutIn, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 101 */
    {0x761E, 0x0000, 2, 200, 3, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateOutIn, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 102 */
    {0x761E, 0x0000, 2, 200, 3, 527, 5, 0, PaletteTransition_ResetBuffers, PaletteTransition_UpdateOutIn, 6, 18, 10, 40, {0x00, 0x00, 0x40, 0x40}, 3}, /* 103 */
};

static inline s32 Scale(s32 n, s32 bits)
{
    if (n >= 0)
        return n >> bits;
    return -((-n) >> bits);
}

s32 BestiaryDisplay_UpdateEntry(struct BestiaryDisplay *p)
{
    s32 i;
    const struct BestiaryDisplayConfig *config;

    if (p->hidden) {
        for (i = 0; i < 6; i++) {
            if (p->animations[i].active)
                DisplayAnimation_SetFlags(&p->animations[i], 1);
        }
        p->sprite.flags |= 1;
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (p->animations[i].active)
            DisplayAnimation_ClearFlags(&p->animations[i], 1);
    }
    p->sprite.flags &= ~1;
    p->holdAnimation = 0;
    config = &gBestiaryDisplayConfigs[p->entry];
    p->config = config;
    if (p->entryChanged) {
        p->swayPhase = 0;
        p->frame = 0;
        p->state = 0;
        PaletteTransition_Restart(p);
    }
    if (config->update)
        config->update(p);
    if (!(config->flags & 4) && !p->holdAnimation) {
        Dir_Decompose(config->directionIndex, &p->dirX, &p->dirY, p->scale);
        DisplayAnimation_SetEntry(p->animations, p->sequence, p->dirX, p->dirY, 1, 0, 5);
        DisplayAnimation_UpdatePlayback(p->animations);
    }
    if (config->flags & 2) {
        s32 angle;
        s32 sway;

        p->swayPhase += config->swaySpeed;
        angle = Scale(p->swayPhase, 5) + 128;
        sway = Scale(config->swayAmplitude * gSineTable[angle & 255], 13);
        p->animations[0].position[1] = p->origin[1] + sway;
    }
    if (!config->overlay) {
        p->sprite.flags |= 1;
    } else {
        p->sprite.flags &= ~1;
        DisplayEntry_SetAnim(p, config->overlay);
    }
    p->entryChanged = 0;
}

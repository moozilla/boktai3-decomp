#include "scene/actor/modifier_list.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
#include "effects/screen/background_controller.h"
#include "gba/macro.h"
#include "gba/syscall.h"

s32 Modifier_CollectSources(struct ModifierSelection *, struct ModifierSelection *,
                            struct ModifierRecord *, u32);

void Modifier_AddSelection(struct ModifierSelection *p, u32 n)
{
    p->mask |= 1 << n;
    p->count += 1;
}

void Modifier_RemoveSelection(struct ModifierSelection *p, u32 n)
{
    p->mask &= ~(1 << n);
    p->count -= 1;
}

u32 Modifier_TestSelection(struct ModifierSelection *p, u32 n)
{
    return p->mask & (1 << n);
}

/* The six-bit field INDEX of the unlocked-parts word for CATEGORY (front, body, tire, special,
 * options, colors). */
u32 Modifier_ReadPackedValue(u32 category, s32 index)
{
    u32 shift = index * 3 * 2;
    u32 mask = 0x3f;
    u32 field;
    s32 word;
    switch (category) {
        case 0:
            word = gGameState->unlockedBikeParts[BIKE_FRONT];
            field = (word >> shift) & mask;
            break;
        case 1:
            word = gGameState->unlockedBikeParts[BIKE_BODY];
            field = (word >> shift) & mask;
            break;
        case 2:
            word = gGameState->unlockedBikeParts[BIKE_TIRE];
            field = (word >> shift) & mask;
            break;
        case 3:
            word = gGameState->unlockedBikeParts[BIKE_SPECIAL];
            field = (word >> shift) & mask;
            break;
        case 4:
            word = gGameState->unlockedBikeOptions;
            field = (word >> shift) & mask;
            break;
        case 5:
            word = gGameState->unlockedBikeColors;
            field = (word >> shift) & mask;
            break;
        default:
            field = 0;
            break;
    }
    return field;
}

/* Fill OUT with the selected bit indices in ascending order; return their count. */
s32 Modifier_EnumerateSelection(struct ModifierSelection *p, s32 *out)
{
    s32 n, i;
    for (i = 0; i < 16; i++)
        out[i] = -1;
    n = 0;
    for (i = 0; i < 24; i++) {
        if (Modifier_TestSelection(p, i) && n <= p->count)
            out[n++] = i;
    }
    return n;
}

s32 Div(s32, s32);

/* Apply one modifier of KIND to VALUE: kinds 0, 7-10 and 12 scale by AMOUNT tenths (0 leaves it),
 * the others add AMOUNT. */
s32 Modifier_ApplyAmount(s32 value, s32 kind, s32 amount)
{
    switch (kind) {
        case 0:
        case 7:
        case 8:
        case 9:
        case 10:
        case 12:
            if (amount != 0)
                value = Div(value * amount, 10);
            break;
        default:
            value = value + amount;
            break;
    }
    return value;
}

s32 Modifier_CollectSources(struct ModifierSelection *actor, struct ModifierSelection *selection,
                            struct ModifierRecord *output, u32 includeSelected)
{
    struct ModifierRecord swap, scratch;
    s32 count = 0;
    s32 i;
    for (i = 0; i < selection->count; i++) {
        ScriptRecord_FindModifierRecord(&scratch, *(gGameState->bikeOptions + i));
        output[count] = scratch;
        count++;
    }
    for (i = 0; i < selection->count; i++) {
        if (*(gGameState->bikeOptions + i) == actor->selectedId)
            return count;
    }
    if (includeSelected == 1) {
        s32 pass;
        s32 j;
        ScriptRecord_FindModifierRecord(&scratch, actor->selectedId);
        output[count] = scratch;
        count++;
        for (pass = 0; pass < 4; pass++) {
            for (j = 0; j < 3; j++) {
                if (output[j].order >= 0 && output[j + 1].order >= 0 &&
                    output[j].order > output[j + 1].order) {
                    swap = output[j];
                    output[j] = output[j + 1];
                    output[j + 1] = swap;
                }
            }
        }
    }
    return count;
}

s32 Modifier_ApplyToStat(struct ModifierSelection *actor, struct ModifierSelection *selection,
                         s32 value, u32 includeSelected, u32 kind)
{
    /* Original frame reserves an unused eight-byte prefix before the records. */
    struct {
        u8 unused[8];
        struct ModifierRecord records[8];
    } workspace;
    s32 total = value;
    struct ModifierRecord *records = workspace.records;
    s32 i;
    s32 count;
    for (i = 0; i < 8; i++)
        records[i].order = -1;
    count = Modifier_CollectSources(actor, selection, records, includeSelected);
    for (i = 0; i < count; i++) {
        if (records[i].kind == kind)
            total = Modifier_ApplyAmount(total, kind, records[i].amount);
    }
    if (total > 999)
        total = 999;
    return total;
}

s32 Modifier_ApplyKindSix(struct ModifierSelection *actor, struct ModifierSelection *selection,
                          s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 6);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindZero(struct ModifierSelection *actor, struct ModifierSelection *selection,
                           s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 0);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindSeven(struct ModifierSelection *actor, struct ModifierSelection *selection,
                            s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 7);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyPositiveKindThree(struct ModifierSelection *actor,
                                    struct ModifierSelection *selection, s32 value,
                                    u32 includeSelected)
{
    if (value <= 0)
        return 0;
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 3);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindEight(struct ModifierSelection *actor, struct ModifierSelection *selection,
                            s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 8);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindNine(struct ModifierSelection *actor, struct ModifierSelection *selection,
                           s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 9);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindTen(struct ModifierSelection *actor, struct ModifierSelection *selection,
                          s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 10);
    if (value > 999)
        value = 999;
    return value;
}

s32 Modifier_ApplyKindTwelve(struct ModifierSelection *actor, struct ModifierSelection *selection,
                             s32 value, u32 includeSelected)
{
    value = Modifier_ApplyToStat(actor, selection, value, includeSelected, 12);
    if (value > 999)
        value = 999;
    return value;
}

void ScriptRecord_FindExtendedModifier(u16 *, s32);

void Modifier_LoadFirstSource(struct ModifierSelection *p)
{
    u16 buf[8];
    ScriptRecord_FindExtendedModifier(buf, p->sourceIds[0]);
    p->values0[0] = buf[3];
    p->values0[1] = buf[2];
}

void ScriptRecord_FindByteModifier(struct ModifierByteSourceInfo *, s32);

void Modifier_LoadSecondSource(struct ModifierSelection *p, const struct ModifierSelection *current)
{
    struct ModifierByteSourceInfo info;
    ScriptRecord_FindByteModifier(&info, p->sourceIds[1]);
    p->values0[2] = info.kindZero;
    p->values0[3] = info.kindSeven;
    p->values0[4] = info.kindSix;
    p->capacity = info.capacity;
}

void ScriptRecord_FindModifier(u16 *, s32);

void Modifier_LoadThirdSource(struct ModifierSelection *p)
{
    u16 buf[6];
    ScriptRecord_FindModifier(buf, p->sourceIds[2]);
    p->valuesE[0] = buf[1];
    p->valuesE[1] = buf[2];
    p->valuesE[2] = buf[3];
}

s32 ScriptRecord_FindAttributeModifier(struct ModifierItemInfo *, s32);

void Modifier_LoadFourthSource(struct ModifierSelection *selection)
{
    struct ModifierItemInfo info;
    if (ScriptRecord_FindAttributeModifier(&info, selection->sourceIds[3]) < 0) {
        selection->valuesE[3] = 0xffff;
        selection->valuesE[4] = -1;
    } else {
        selection->valuesE[3] = info.value6;
        selection->valuesE[4] = info.value4;
    }
}

void ModifierMenu_SelectPendingSource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    s32 id;
    switch (menu->mode) {
        case 0: {
            s32 category;
            id = menu->choice.cursor.index;
            category = menu->choice.cursor.category;
            if (category == 0) {
                pending->sourceIds[0] = id;
                Modifier_LoadFirstSource(pending);
            } else if (category == 1) {
                pending->sourceIds[1] = id;
                Modifier_LoadSecondSource(pending, &menu->current);
            } else if (category == 2) {
                pending->sourceIds[2] = id;
                Modifier_LoadThirdSource(pending);
            } else {
                pending->sourceIds[3] = id;
                Modifier_LoadFourthSource(pending);
            }
            break;
        }
        case 1: {
            s32 category = menu->choice.cursor.category;
            s32 index = menu->choice.cursor.index;
            id = category * 6 + index;
            pending->selectedId = id;
            Modifier_LoadSecondSource(pending, &menu->current);
            break;
        }
        case 2: {
            s32 category = menu->choice.cursor.category;
            s32 index = menu->choice.cursor.index;
            id = category * 6 + index;
            pending->secondaryId = id;
            break;
        }
    }
}

s32 ModifierMenu_CommitFirstSource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->values0[0] = pending->values0[0];
    current->values0[1] = pending->values0[1];
    current->sourceIds[0] = pending->sourceIds[0];
    gGameState->bikeParts[BIKE_FRONT] = current->sourceIds[0];
    return 0;
}

s32 ModifierMenu_CommitSecondSource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->values0[2] = pending->values0[2];
    current->values0[3] = pending->values0[3];
    current->values0[4] = pending->values0[4];
    current->capacity = pending->capacity;
    current->sourceIds[1] = pending->sourceIds[1];
    gGameState->bikeParts[BIKE_BODY] = current->sourceIds[1];
    return 0;
}

void ModifierMenu_ReconcileSelection(struct ModifierMenu *menu)
{
    struct ModifierSelection *current = &menu->current;
    s32 count, index;
    u32 mask;
    if (current->count > current->capacity) {
        count = 0;
        mask = 0;
        for (index = 0; index <= 31; index++) {
            if (Modifier_TestSelection(current, index)) {
                mask |= 1 << index;
                count++;
                if (count >= current->capacity)
                    break;
            }
        }
        current->count = count;
        current->mask = mask;
        if (menu->mode == 0)
            menu->changed = 1;
    }
    for (index = 0; index <= 3; index++)
        *(gGameState->bikeOptions + index) = -1;
    for (count = 0, index = 0; index <= 31; index++) {
        if (Modifier_TestSelection(current, index)) {
            *(gGameState->bikeOptions + count) = index;
            count++;
        }
    }
}

s32 ModifierMenu_CommitThirdSource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->valuesE[0] = pending->valuesE[0];
    current->valuesE[1] = pending->valuesE[1];
    current->valuesE[2] = pending->valuesE[2];
    current->sourceIds[2] = pending->sourceIds[2];
    gGameState->bikeParts[BIKE_TIRE] = current->sourceIds[2];
    return 0;
}

s32 ModifierMenu_CommitFourthSource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->valuesE[3] = pending->valuesE[3];
    current->valuesE[4] = pending->valuesE[4];
    current->sourceIds[3] = pending->sourceIds[3];
    gGameState->bikeParts[BIKE_SPECIAL] = current->sourceIds[3];
    return 0;
}

s32 ModifierMenu_CommitSelection(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->selectedId = pending->selectedId;
    current->count = pending->count;
    current->mask = pending->mask;
    /* No return statement; the caller ignores the result. */
}

s32 ModifierMenu_ToggleSelection(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    s32 id;
    current->selectedId = pending->selectedId;
    id = pending->selectedId;
    if (Modifier_TestSelection(current, id))
        Modifier_RemoveSelection(current, id);
    else {
        if (current->count >= current->capacity)
            return -1;
        Modifier_AddSelection(current, id);
    }
    return 0;
}

s32 ModifierMenu_CommitSecondarySource(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    current->secondaryId = pending->secondaryId;
    gGameState->bikeColor = current->secondaryId;
    return 0;
}

void LinkSession_SetMenuRequest(u32);

void ModifierMenu_CloseScript(struct ModifierMenu *menu)
{
    if (menu->script) {
        Script_Call(menu->script, 0);
        menu->script = 0;
    }
    if (Engine_PauseBits(0x800))
        LinkSession_SetMenuRequest(1);
}

extern u8 gModifierMenuCategoryCounts[];

void ScreenTransition_SendCommand(u32, u32, u32, u32, u32, u32, u32);

void ModifierMenu_BeginClose(struct ModifierMenu *p)
{
    p->state = 3;
    p->stateFrame = 0;
    if (p->choice.cursor.category >= gModifierMenuCategoryCounts[p->mode])
        p->choice.cursor.category = 0;
    ScreenTransition_SendCommand(1, 5, 4, 4, 4, 0xFFFF, 0);
}

u32 StateFlags_GetCategoryBit(s32, s32);

s32 ModifierMenu_ApplyPendingSource(struct ModifierMenu *menu)
{
    s32 result = -1;
    switch (menu->mode) {
        case 0:
            if (!StateFlags_GetCategoryBit(menu->choice.cursor.category, menu->choice.cursor.index))
                break;
            if (menu->choice.cursor.category == 0)
                result = ModifierMenu_CommitFirstSource(menu);
            else if (menu->choice.cursor.category == 1) {
                result = ModifierMenu_CommitSecondSource(menu);
                ModifierMenu_ReconcileSelection(menu);
            } else if (menu->choice.cursor.category == 2)
                result = ModifierMenu_CommitThirdSource(menu);
            else
                result = ModifierMenu_CommitFourthSource(menu);
            break;
        case 1: {
            s32 category = menu->choice.cursor.category;
            s32 index = menu->choice.cursor.index;
            if (!StateFlags_GetCategoryBit(4, category * 6 + index))
                break;
            result = ModifierMenu_ToggleSelection(menu);
            ModifierMenu_ReconcileSelection(menu);
            break;
        }
        case 2: {
            s32 category = menu->choice.cursor.category;
            s32 index = menu->choice.cursor.index;
            if (StateFlags_GetCategoryBit(5, category * 6 + index))
                result = ModifierMenu_CommitSecondarySource(menu);
            break;
        }
    }
    return result;
}

void Bg_FillTilemapRectangle(s32, s32, s32, s32, s32, s32, s32, s32);

void Text_DrawNumber(s32, s32, s32, s32, s32, s32, s32);

void ModifierMenu_DrawStatComparison(s32 current, s32 next, s32 x, s32 y, u32 kind)
{
    s32 change;
    s32 palette;
    switch (kind) {
        case 1:
        case 8:
        case 10:
            change = current - next;
            break;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
        default:
            change = next - current;
            break;
    }
    if (change > 0)
        palette = 0x31;
    else if (change < 0)
        palette = 0x21;
    else
        palette = 0x11;
    if (kind == 9) {
        if (current < 0 && next < 0) {
            Bg_FillTilemapRectangle(2, x, y, 3, 1, 0x10, 0, 0);
            return;
        }
    } else if (kind == 10) {
        if (current < 0 && next < 0) {
            Bg_FillTilemapRectangle(2, x, y, 3, 1, 0x10, 0, 0);
            return;
        }
    }
    Text_DrawNumber(2, x, y, next, palette, 3, 0);
}

void Bg_FillTilemapRectangle(s32, s32, s32, s32, s32, s32, s32, s32);

void ModifierMenu_DrawUnavailableStat(u32 x, u32 y, u32 width)
{
    Bg_FillTilemapRectangle(2, x, y, width, 1, 0x10, 0, 0);
}

void Bg_SetTilemapEntry(s32, s32, s32, s32, s32, s32);

void ModifierMenu_DrawCapacity(s32 used, s32 current, s32 next, s32 x, s32 y)
{
    s32 change = next - current;
    s32 tile;
    s32 i;
    Bg_FillTilemapRectangle(2, x, y, 4, 1, 1, 0, 0);
    if (change > 0)
        tile = 0x3b;
    else if (change < 0)
        tile = 0x2b;
    else
        tile = 0x1b;
    for (i = 0; i < next; i++) {
        s32 filled = tile;
        if (i < used)
            filled++;
        Bg_SetTilemapEntry(2, x + i, y, filled, 0, 0);
    }
}

void ModifierMenu_DrawFirstSourceStats(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    s32 first = Modifier_ApplyPositiveKindThree(pending, current, current->values0[0], 0);
    s32 second = Modifier_ApplyKindNine(pending, current, current->values0[1], 0);
    s32 nextFirst =
        Modifier_ApplyPositiveKindThree(pending, current, pending->values0[0], menu->mode);
    s32 nextSecond = Modifier_ApplyKindNine(pending, current, pending->values0[1], menu->mode);
    switch (menu->state) {
        case 0:
        case 2:
            ModifierMenu_DrawStatComparison(first, first, 21, 4, 0);
            ModifierMenu_DrawStatComparison(second, second, 21, 5, 1);
            break;
        case 1:
            if (StateFlags_GetCategoryBit(menu->choice.cursor.category,
                                          menu->choice.cursor.index)) {
                ModifierMenu_DrawStatComparison(first, nextFirst, 8, 13, 0);
                ModifierMenu_DrawStatComparison(second, nextSecond, 8, 14, 1);
            } else {
                ModifierMenu_DrawUnavailableStat(8, 13, 3);
                ModifierMenu_DrawUnavailableStat(8, 14, 3);
            }
            break;
    }
}

void ModifierMenu_DrawSecondSourceStats(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    s32 first = Modifier_ApplyKindZero(pending, current, current->values0[2], 0);
    s32 second = Modifier_ApplyKindSeven(pending, current, current->values0[3], 0);
    s32 third = Modifier_ApplyKindSix(pending, current, current->values0[4], 0);
    s32 count = current->count;
    s32 capacity = current->capacity;
    s32 nextFirst;
    s32 nextSecond;
    s32 nextThird;
    s32 nextCapacity;
    if (menu->mode == 1) {
        nextFirst = Modifier_ApplyKindZero(pending, current, current->values0[2], 1);
        nextSecond = Modifier_ApplyKindSeven(pending, current, current->values0[3], menu->mode);
        nextThird = Modifier_ApplyKindSix(pending, current, current->values0[4], menu->mode);
        nextCapacity = current->capacity;
    } else {
        nextFirst = Modifier_ApplyKindZero(pending, current, pending->values0[2], menu->mode);
        nextSecond = Modifier_ApplyKindSeven(pending, current, pending->values0[3], menu->mode);
        nextThird = Modifier_ApplyKindSix(pending, current, pending->values0[4], menu->mode);
        nextCapacity = pending->capacity;
    }
    switch (menu->state) {
        case 0:
        case 2:
            ModifierMenu_DrawStatComparison(first, first, 21, 6, 2);
            ModifierMenu_DrawStatComparison(second, second, 21, 7, 3);
            ModifierMenu_DrawStatComparison(third, third, 21, 8, 4);
            ModifierMenu_DrawCapacity(count, capacity, capacity, 21, 9);
            break;
        case 1:
            if (menu->mode == 0) {
                if (StateFlags_GetCategoryBit(menu->choice.cursor.category,
                                              menu->choice.cursor.index)) {
                    ModifierMenu_DrawStatComparison(first, nextFirst, 8, 13, 2);
                    ModifierMenu_DrawStatComparison(second, nextSecond, 8, 14, 3);
                    ModifierMenu_DrawStatComparison(third, nextThird, 8, 15, 4);
                    ModifierMenu_DrawCapacity(count, capacity, nextCapacity, 8, 16);
                } else {
                    ModifierMenu_DrawUnavailableStat(8, 13, 3);
                    ModifierMenu_DrawUnavailableStat(8, 14, 3);
                    ModifierMenu_DrawUnavailableStat(8, 15, 3);
                    ModifierMenu_DrawUnavailableStat(8, 16, 3);
                }
            } else if (menu->mode == 1) {
                if (StateFlags_GetCategoryBit(4, menu->choice.cursor.index +
                                                     menu->choice.cursor.category * 6)) {
                    ModifierMenu_DrawStatComparison(first, nextFirst, 8, 13, 2);
                    ModifierMenu_DrawStatComparison(second, nextSecond, 8, 14, 3);
                    ModifierMenu_DrawStatComparison(third, nextThird, 8, 15, 4);
                    ModifierMenu_DrawCapacity(count, capacity, nextCapacity, 8, 16);
                } else {
                    ModifierMenu_DrawUnavailableStat(8, 13, 3);
                    ModifierMenu_DrawUnavailableStat(8, 14, 3);
                    ModifierMenu_DrawUnavailableStat(8, 15, 3);
                    ModifierMenu_DrawUnavailableStat(8, 16, 3);
                }
            } else {
                ModifierMenu_DrawStatComparison(first, first, 8, 13, 2);
                ModifierMenu_DrawStatComparison(second, second, 8, 14, 3);
                ModifierMenu_DrawStatComparison(third, third, 8, 15, 4);
                ModifierMenu_DrawCapacity(count, capacity, capacity, 8, 16);
            }
            break;
    }
}

void ModifierMenu_DrawThirdSourceStats(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    s32 first = current->valuesE[0];
    s32 second = Modifier_ApplyKindTwelve(pending, current, current->valuesE[1], 0);
    s32 third = Modifier_ApplyKindEight(pending, current, current->valuesE[2], 0);
    s32 nextFirst = pending->valuesE[0];
    s32 nextSecond = Modifier_ApplyKindTwelve(pending, current, pending->valuesE[1], menu->mode);
    s32 nextThird = Modifier_ApplyKindEight(pending, current, pending->valuesE[2], menu->mode);
    switch (menu->state) {
        case 0:
        case 2:
            ModifierMenu_DrawStatComparison(first, first, 21, 10, 6);
            ModifierMenu_DrawStatComparison(second, second, 21, 11, 7);
            ModifierMenu_DrawStatComparison(third, third, 21, 12, 8);
            break;
        case 1:
            if (StateFlags_GetCategoryBit(menu->choice.cursor.category,
                                          menu->choice.cursor.index)) {
                ModifierMenu_DrawStatComparison(first, nextFirst, 8, 13, 6);
                ModifierMenu_DrawStatComparison(second, nextSecond, 8, 14, 7);
                ModifierMenu_DrawStatComparison(third, nextThird, 8, 15, 8);
            } else {
                ModifierMenu_DrawUnavailableStat(8, 13, 3);
                ModifierMenu_DrawUnavailableStat(8, 14, 3);
                ModifierMenu_DrawUnavailableStat(8, 15, 3);
            }
            break;
    }
}

void Bg_SetTilemapEntry(s32, s32, s32, s32, s32, s32);

void ModifierMenu_DrawFourthSourceStats(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    struct ModifierSelection *current = &menu->current;
    s32 first = Modifier_ApplyPositiveKindThree(pending, current, current->valuesE[3], menu->mode);
    s32 second = Modifier_ApplyKindTen(pending, current, current->valuesE[4], menu->mode);
    s32 nextFirst =
        Modifier_ApplyPositiveKindThree(pending, current, pending->valuesE[3], menu->mode);
    s32 nextSecond = Modifier_ApplyKindTen(pending, current, pending->valuesE[4], menu->mode);
    switch (menu->state) {
        case 0:
        case 2: {
            ModifierMenu_DrawStatComparison(first, first, 25, 4, 9);
            ModifierMenu_DrawStatComparison(second, second, 25, 5, 10);
            Bg_SetTilemapEntry(2, 24, 4, 0x1d, 0, 0);
            Bg_SetTilemapEntry(2, 28, 4, 0x1d, 1, 0);
            Bg_SetTilemapEntry(2, 24, 5, 0x1d, 0, 0);
            Bg_SetTilemapEntry(2, 28, 5, 0x1d, 1, 0);
            break;
        }
        case 1: {
            if (StateFlags_GetCategoryBit(menu->choice.cursor.category,
                                          menu->choice.cursor.index)) {
                ModifierMenu_DrawStatComparison(first, nextFirst, 8, 13, 9);
                ModifierMenu_DrawStatComparison(second, nextSecond, 8, 14, 10);
            } else {
                ModifierMenu_DrawUnavailableStat(8, 13, 3);
                ModifierMenu_DrawUnavailableStat(8, 14, 3);
            }
            Bg_SetTilemapEntry(2, 7, 13, 0x1d, 0, 0);
            Bg_SetTilemapEntry(2, 11, 13, 0x1d, 1, 0);
            Bg_SetTilemapEntry(2, 7, 14, 0x1d, 0, 0);
            Bg_SetTilemapEntry(2, 11, 14, 0x1d, 1, 0);
            break;
        }
    }
}

u32 ModifierMenu_LoadBackground(struct ModifierMenu *menu, u32 flags)
{
    menu->backgroundResource = ScriptProc_Start(0xC091, 0xCE15);
    Bg_SetupLayers(1, 0, menu->backgroundResource, 0, 0, 1, &flags);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    menu->tilemap = (u8 *)ScriptProc_Start(0x92B3, 0xA2F6) + 0x14;
    CpuCopy16(menu->tilemap, gBgPaletteBuffer, 0x200);
    return 0;
}

u32 ModifierMenu_StartBackgroundScript(struct ModifierMenu *menu)
{
    u32 flags = 3;
    menu->backgroundScript = ScriptProc_Start(0xC091, 0xA597);
    Bg_SetupLayers(0, 0, menu->backgroundScript, 0, 0, 1, &flags);
    return 0;
}

void ModifierMenu_ClearBackground(void)
{
    Bg_ClearTilemap(0);
}

void Bg_ResetScale(u32);

void ModifierMenu_ResetBackground(struct ModifierMenu *menu)
{
    Bg_ResetScale(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
}

void ModifierMenu_DrawBackground(struct ModifierMenu *menu)
{
    s32 visible;
    switch (menu->state) {
        case 0:
            visible = 0;
            break;
        case 1:
            visible = 1;
            break;
        case 2:
            visible = 0;
            ModifierMenu_ResetBackground(menu);
            break;
        default:
            visible = 0;
            break;
    }
    Bg_SetLayerMap(2, menu->backgroundResource, visible);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
}

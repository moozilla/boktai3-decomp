#include "script/script_virtual_machine.h"
#include "engine/ram.h"
#include "engine/runtime.h"
#include "gba/io_reg.h"
// Decodes operands until the terminating zero type and clears the PC
// Duplicate body of Script_GetValueSafe: Script_ReadValueSafe at the current PC; called by Script_DiscardValueIfZero
// Unlinks a command table node from the list; counterpart of Script_RegisterCommandTable
// Binary search by key over a ScriptArchiveEntry table returning the entry pointer

s32 Script_FindResourceKey(u32 key, u16 *tbl, s32 x, s32 lo, s32 hi)
{
    s32 mid;
    while (lo < hi) {
        mid = (lo + hi) >> 1;
        if (tbl[mid] < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (tbl[lo] == key)
        return lo;
    return -1;
}

struct ScriptResourceHeader {
    u32 count;
    u32 keys, records, reserved;
};

u8 *Script_LookupResource(u8 *base, u32 unused, u16 key, u16 context)
{
    struct ScriptResourceHeader header = *(struct ScriptResourceHeader *)base;
    s32 index;
    header.keys += (u32)base;
    header.records += (u32)base;
    index = Script_FindResourceKey(key, (u16 *)header.keys, context, 0, header.count - 1);
    if (index < 0 || (u32)index >= header.count)
        return 0;
    return (u8 *)(((u32 *)header.records)[index] + (u32)base);
}

u32 Script_LookupArchive(u32 key, struct ScriptArchiveEntry *tbl, s32 lo, s32 hi)
{
    s32 mid;
    while (lo < hi) {
        mid = (lo + hi) >> 1;
        if (tbl[mid].key < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (tbl[lo].key == key)
        return tbl[lo].value;
    return 0;
}

extern struct ScriptArchiveEntry gScriptArchiveTable[];

void *ScriptProc_Start(u16 key, u16 context)
{
    u32 special = 0;
    u16 saved_context = context;
    u32 combined;
    u8 *result;
    switch (key) {
        case 0x922E:
            key = 0x9225;
            context = 0x5130;
            special = 1;
            break;
        case 0x92B3:
            key = 0x9305;
            context = 0xD710;
            special = 1;
            break;
        case 0x9B1B:
            key = 0x9A65;
            context = 0x4679;
            special = 1;
            break;
        case 0x98F5:
            key = 0x9B05;
            context = 0x2117;
            special = 1;
            break;
        case 0xA635:
            key = 0xA705;
            context = 0x6D24;
            special = 1;
            break;
        case 0xAE6C:
            key = 0xAF05;
            context = 0xAC2C;
            special = 1;
            break;
        case 0xC091:
            key = 0xC305;
            context = 0xE53E;
            special = 1;
            break;
        case 0xCB05:
            key = 0xC8E5;
            context = 0x5F29;
            special = 1;
            break;
        case 0xCEEF:
            key = 0xCEE5;
            context = 0x4F2D;
            special = 1;
            break;
        case 0xCEAA:
            key = 0xCF05;
            context = 0xA4D;
            special = 1;
            break;
    }
    combined = (key << 16) | context;
    result = (u8 *)Script_LookupArchive(combined, gScriptArchiveTable, 0, 10);
    if (special == 1) {
        u32 third = saved_context;
        result = Script_LookupResource(result, key, third, combined);
    }
    return result;
}

u8 *Script_DecodePacket(u8 *p, u32 *length)
{
    s32 size = *p & 15;
    switch (size) {
        case 13:
            *length = p[1];
            return p + 2;
        case 14: {
            u32 high = p[2] << 8;
            *length = p[1] | high;
            return p + 3;
        }
        case 15: {
            u8 *payload = p + 1;
            *length = (payload[2] << 16) | (payload[1] << 8) | payload[0];
            return p + 4;
        }
        default:
            *length = size;
            return p + 1;
    }
}

u8 *Script_DecodeCommandOffset(u8 *p, u32 *out)
{
    if (p[0] & 0x80) {
        *out = ((p[0] << 8) | p[1]) & 0x7FFF;
        return p + 2;
    }
    *out = p[0];
    return p + 1;
}

u8 *Script_DecodeOperand(u8 *p, s32 *type, s32 *value)
{
    u32 length;
    u8 *cursor = p;
    s32 opcode = *cursor;
    s32 family = opcode & 0xF0;
    if ((family & 0xC0) == 0xC0) {
        *type = 9;
        *value = (*cursor & ~0xC0) - 1;
        cursor++;
    } else if (!family) {
        *type = opcode;
        cursor++;
        switch (opcode) {
            case 0:
                cursor = 0;
                break;
            case 8: {
                s32 high = cursor[1] << 8;
                *value = cursor[0] | high;
                cursor += 2;
                break;
            }
            case 1: {
                s32 high = cursor[1] << 8;
                *value = (s16)(cursor[0] | high);
                cursor += 2;
                break;
            }
            case 9:
            case 10:
            case 13:
                *value = (cursor[3] << 24) | (cursor[2] << 16) | (cursor[1] << 8) | cursor[0];
                cursor += 4;
                break;
            case 6: {
                s32 high = cursor[1] << 8;
                *value = high | cursor[0];
                cursor += 2;
                break;
            }
            case 2:
            case 3:
            case 4:
                *value = *cursor++;
                break;
            case 7:
                *value = (s32)(cursor + 1);
                cursor += *cursor + 1;
                break;
            case 14: {
                s32 high = cursor[1] << 8;
                *value = (s32)Text_LookupString(cursor[0] | high);
                *type = 7;
                cursor += 2;
                break;
            }
        }
    } else {
        *type = family;
        switch (family) {
            case 0x10:
            case 0x20:
                return Script_DecodeVariableValue(p, type, value);
            case 0x40:
                if ((*cursor & 15) == 15) {
                    *value = Script_GetCallArgument(cursor[1] + 15);
                    cursor++;
                } else
                    *value = Script_GetCallArgument(*cursor & 15);
                *type = 9;
                cursor++;
                break;
            case 0x90:
                *value = Script_GetStackArgument(*cursor & 15);
                *type = 9;
                cursor++;
                break;
            case 0x80:
                cursor = Script_DecodePacket(cursor, &length);
                *value = (s32)cursor;
                cursor += length;
                break;
            case 0x30:
                cursor = Script_DecodePacket(cursor, &length);
                *value = Script_EvalExpression(cursor);
                cursor += length;
                break;
            case 0x50:
                cursor = Script_DecodePacket(cursor, &length);
                *type |= *cursor << 16;
                *value = (s32)(cursor + 1);
                cursor += length;
                break;
        }
    }
    return cursor;
}

void Script_ResetArgumentStack(void)
{
    gScriptVm.argSp = gScriptVm.stack + 25;
}

u32 *Script_PushArgumentFrame(u32 a, u32 b)
{
    if (a == 0)
        return 0;
    else {
        u32 *p = gScriptVm.argSp;
        u32 *q = p + b;
        *q++ = a;
        gScriptVm.argSp = q;
        return p;
    }
}

void Script_RestoreArgumentStack(u32 *p)
{
    if (p)
        gScriptVm.argSp = p;
}

u32 Script_GetCallArgument(s32 n)
{
    if (!n)
        return gScriptVm.result;
    else {
        const struct ScriptUtilityArguments *args = (const void *)gScriptVm.argSp[-1];
        return args->values[n - 1];
    }
}

u32 Script_GetStackArgument(s32 depth)
{
    return *(gScriptVm.argSp - (depth + 1));
}

void Script_SetStackArgument(s32 depth, u32 value)
{
    *(gScriptVm.argSp - (depth + 1)) = value;
}

void Script_ResetKeywordStack(void)
{
    gScriptVm.keywordSp = gScriptVm.stack;
}

void Script_PushCtrlNextKeyword(u32 v)
{
    *gScriptVm.keywordSp++ = v;
}

void Script_PopCtrlNextKeyword(void)
{
    gScriptVm.keywordSp--;
}

void Script_SetPc(u8 *p)
{
    gScriptVm.pc = p;
}

/* engine.h declares this s32(s32); the real parameter is a byte (the prologue
 * zero-extends it) -- narrow it explicitly so the body still matches. */

s32 Script_SeekToKeyword(s32 keyword)
{
    u8 k = keyword;
    s32 a, b;
    u8 *p = (u8 *)gScriptVm.keywordSp[-1];
    for (;;) {
        p = Script_DecodeOperand(p, &a, &b);
        if (a == 0)
            return 0;
        if ((a & 0xF0) == 0x50 && (a >> 16) == k) {
            gScriptVm.pc = (u8 *)b;
            return b;
        }
    }
}

s32 Script_ReadNextKeyword(void)
{
    s32 a, b;
    u8 *p = gScriptVm.pc;
    if (p == 0)
        return 0;
    if (*p == 0)
        return 0;
    for (;;) {
        p = Script_DecodeOperand(p, &a, &b);
        if (a == 0)
            return 0;
        if ((a & 0xF0) != 0x50)
            continue;
        gScriptVm.pc = (u8 *)b;
        return a >> 16;
    }
}

s32 Script_ReadValue(const void *p)
{
    s32 a, b;
    gScriptVm.pc = Script_DecodeOperand((u8 *)p, &a, &b);
    return b;
}

s32 Script_ReadVector32(u8 *p, s32 *destination)
{
    s32 type, value;
    s32 count;
    for (count = 0; count < 3; count++) {
        p = Script_DecodeOperand(p, &type, &value);
        destination[count] = value;
    }
    gScriptVm.pc = p;
    return 0;
}

s32 Script_ReadVector16(u8 *p, s16 *destination)
{
    s32 type, value;
    s32 count;
    for (count = 0; count < 3; count++) {
        p = Script_DecodeOperand(p, &type, &value);
        destination[count] = value;
    }
    gScriptVm.pc = p;
    return 0;
}

u32 Script_ReadValueSafe(u8 *p)
{
    s32 a, b;
    if (p) {
        gScriptVm.pc = Script_DecodeOperand(p, &a, &b);
        if (gScriptVm.pc)
            return b;
    }
    return 0;
}

u32 Script_ReadString(u8 *p)
{
    return Script_ReadValueSafe(p);
}

s32 Script_ParseStringRef(const void *pc)
{
    const u8 *p = pc;
    s32 v = (s16)((p[2] << 8) | p[1]);
    gScriptVm.pc = (u8 *)p + 3;
    return v;
}

void Script_ReadReference(struct ScriptUtilityReference *ref)
{
    gScriptVm.pc = Script_DecodeVariableReference(Script_GetPc(), ref);
}

/* Gap: scans operands from a hidden cursor argument until the terminating zero
 * type and clears the PC. gbadisasm left it as data; no caller (bl or pointer)
 * has been found yet. See symbols/progress_functions.csv. */
u8 *Script_SkipOperandsToEnd(u8 *p)
{
    s32 type, value;
    u8 **pc;
    do {
        p = Script_DecodeOperand(p, &type, &value);
        pc = &gScriptVm.pc;
    } while (type != 0);
    *pc = (u8 *)type;
    return p;
}

u8 *Script_GetPc(void)
{
    u8 *p = gScriptVm.pc;
    if (p == 0 || *p == 0 || (*p & 0xF0) == 0x50)
        return 0;
    return p;
}

s32 Script_GetValue(void)
{
    return Script_ReadValue(Script_GetPc());
}

/* Script_GetVector32: Reads a three component thirty two bit vector from the current script PC */

s32 Script_GetVector32(void *p)
{
    return Script_ReadVector32(Script_GetPc(), p);
}

/* Script_GetVector: Decodes three operands at the current script cursor into a signed 16-bit vector */

s32 Script_GetVector(void *p)
{
    return Script_ReadVector16(Script_GetPc(), p);
}

/* Same body as Script_GetValueSafe (0821AB88); kept as a separate ROM function. */

u32 Script_ReadValueSafeAtPc(void)
{
    return Script_ReadValueSafe(Script_GetPc());
}

u32 Script_GetValueSafe(void)
{
    return Script_ReadValueSafe(Script_GetPc());
}

/* Script_GetStringRef: Parses a string reference at the current script cursor and advances it */

s32 Script_GetStringRef(void)
{
    return Script_ParseStringRef(Script_GetPc());
}

s32 Script_GetKeywordValue(s32 keyword, s32 defaultValue)
{
    if (Script_SeekToKeyword((u8)keyword) != 0)
        return Script_ReadValue(Script_GetPc());
    return defaultValue;
}

void Script_ResetStacks(void)
{
    Script_ResetArgumentStack();
    Script_ResetKeywordStack();
}

void Script_ClearCommandTables(void)
{
    gScriptCommandTables = 0;
}

u32 Script_RegisterCommandTable(struct ScriptCommandTable *n)
{
    n->next = gScriptCommandTables;
    gScriptCommandTables = n;
    return 0;
}

/* Gap: unlinks a command table from the registered list, returning 0 if found in
 * the middle, -1 if it was the head or not found. gbadisasm left it as data; no
 * caller (bl or pointer) has been found yet. See symbols/progress_functions.csv. */
s32 Script_UnregisterCommandTable(struct ScriptCommandTable *n)
{
    struct ScriptCommandTable *cur;
    struct ScriptCommandTable *prev;
    if (gScriptCommandTables == n)
        gScriptCommandTables = n->next;
    cur = gScriptCommandTables;
    prev = cur;
    while (cur != 0) {
        if (cur == n) {
            prev->next = cur->next;
            return 0;
        }
        prev = cur;
        cur = cur->next;
    }
    return -1;
}

struct ScriptCommandEntry *Script_FindCommand(u32 key)
{
    struct ScriptCommandTable *b = gScriptCommandTables;
    while (b) {
        struct ScriptCommandEntry *e = b->entries;
        s32 n = b->count;
        for (; n > 0; e++, n--)
            if (e->key == key)
                return e;
        b = b->next;
    }
    return 0;
}

u8 *Script_ExecuteNativeCommand(u8 *p)
{
    u32 len;
    u32 id = (p[1] << 8) | p[0];
    struct ScriptCommandEntry *e;
    p += 2;
    e = Script_FindCommand(id);
    p = Script_DecodeCommandOffset(p, &len);
    Script_PushCtrlNextKeyword((u32)(p + len));
    Script_SetPc(p);
    p = Callback_InvokeActor(p, e->callback);
    Script_PopCtrlNextKeyword();
    return p;
}

u32 *Script_ReadProcTable(u32 *p, u32 *n)
{
    u32 count = 0;
    u32 *q = p;
    while (*q != (u32)-1) {
        q++;
        count++;
    }
    *n = count;
    return q + 1;
}

u8 *Script_GetProcedure(u32 id, u32 *out)
{
    u32 idx = (id & 0x7FFFFFFF) - 1;
    struct ScriptProcedureTable *t = &gScriptProcedureTable;
    const union ScriptProcedureEntry *entry = t->entries + idx;
    *out = entry->bytes.metadata;
    return t->body + (entry->packed & SCRIPT_PROCEDURE_OFFSET_MASK);
}

s32 Script_Call(u32 id, void *b)
{
    u32 x, y;
    return Script_RunProcedureBlock(Script_DecodePacket(Script_GetProcedure(id, &x), &y), b, x);
}

s32 Script_CallInlineProcedure(u8 *p)
{
    s32 values[16], type, value;
    struct ScriptUtilityArguments args;
    s32 high = p[1] << 8;
    s32 id = (s16)(p[0] | high);
    s32 count;
    p += 2;
    count = 0;
    for (;;) {
        p = Script_DecodeOperand(p, &type, &value);
        if (!type)
            break;
        values[count++] = value;
    }
    args.count = count;
    args.values = values;
    return Script_Call(id, &args);
}

/* Gap: a binary search by key over a ScriptArchiveEntry table, returning the entry
 * pointer (not its value, unlike Script_LookupArchive). gbadisasm left it as data;
 * no caller (bl or pointer) has been found yet. See symbols/progress_functions.csv. */
void *Script_FindArchiveEntry(void *table, u32 key, s32 count)
{
    struct ScriptArchiveEntry *tbl = table;
    s32 lo = 0, hi = count - 1;
    s32 mid;
    while (lo < hi) {
        mid = (lo + hi) >> 1;
        if (tbl[mid].key < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (tbl[lo].key == key)
        return &tbl[lo];
    return 0;
}

static inline u32 read_word(u8 *p)
{
    return (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

u8 *Text_LookupString(s32 id)
{
    u32 offset = read_word(gScriptSectionBases.stringOffsets + id * 4);
    return gScriptSectionBases.stringData + (offset & 0x7FFFFFFF);
}

s32 Script_LoadScript(u8 *p)
{
    u32 count;
    struct ScriptProcedureTable *ctx = &gScriptProcedureTable;
    u8 *base;
    gSaveStateSignature = read_word(p);
    p += 4;
    base = (u8 *)Script_ReadProcTable((u32 *)p, &count);
    ctx->entries = (const void *)p;
    ctx->count = count;
    gScriptSectionBases.base = base;
    gScriptSectionBases.stringOffsets = base + read_word(base + 4);
    gScriptSectionBases.stringData = base + read_word(base + 8);
    gScriptSectionBases.sectionThree = base + read_word(base + 12);
    base += read_word(base);
    ctx->body = base + 4;
    ctx->mainBlock = (u8 *)(read_word(base) + (u32)base) + 8;
    return 0;
}

/* Script_GetSectionThreeData: Returns data after the fourth resolved section pointer's header with section purpose tentative */

u8 *Script_GetSectionThreeData(void)
{
    return gScriptSectionBases.sectionThree + 4;
}

void Script_SaveContext(struct ScriptSavedContext *context)
{
    context->procedures = gScriptProcedureTable;
    context->sections = gScriptSectionBases;
}

void Script_RestoreContext(const struct ScriptSavedContext *context)
{
    gScriptProcedureTable = context->procedures;
    gScriptSectionBases = context->sections;
}

u32 Script_ExecuteBlock(u8 *p, u32 a, u32 b)
{
    u32 length;
    u32 *saved;
    saved = Script_PushArgumentFrame(a, b);
    while (p) {
        switch (*p & 0xF0) {
            case 0x60:
                p = Script_DecodePacket(p, &length);
                if (Script_ExecuteNativeCommand(p) == 1) {
                    p = (u8 *)1;
                    goto done;
                }
                p += length;
                break;
            case 0x70:
                p = Script_DecodePacket(p, &length);
                gScriptVm.result = Script_CallInlineProcedure(p);
                p += length;
                break;
            case 0x30:
                p = Script_DecodePacket(p, &length);
                gScriptVm.result = Script_EvalExpression(p);
                p += length;
                break;
            case 0:
                goto stop;
        }
    }
stop:
    p = 0;
done:
    Script_RestoreArgumentStack(saved);
    return (u32)p;
}

u32 Script_RunBlock(u32 a, struct ScriptUtilityArguments *b)
{
    if (Script_ExecuteBlock((u8 *)a, (u32)b, 0) == 1)
        return gScriptVm.result;
    return gScriptVm.result = 0;
}

static struct ScriptUtilityArguments sScriptMainBlockArguments = {0, 0, NULL};

u32 Script_RunProcedureBlock(u32 a, const u8 *b, u32 c)
{
    if (b == 0)
        b = (const void *)&sScriptMainBlockArguments;
    if (Script_ExecuteBlock((u8 *)a, (u32)b, c) == 1)
        return gScriptVm.result;
    return gScriptVm.result = 0;
}

void Script_RunMainBlock(void)
{
    u32 x;
    Script_RunBlock((u32)Script_DecodePacket(gScriptProcedureTable.mainBlock, &x),
                    &sScriptMainBlockArguments);
}

s32 Script_DiscardValueIfZero(void)
{
    if (Script_GetValue() == 0)
        Script_ReadValueSafeAtPc();
    return 0;
}

void Script_SetEntryProcedure(u16 v)
{
    gScriptEntryProcedure = v;
}

void Script_InitRuntime(void)
{
    Script_ResetStacks();
    GameState_ClearActiveRegions();
    Script_ClearCommandTables();
    Script_RegisterBuiltinCommands();
    Script_LoadScript(ScriptProc_Start(0xA8D9, 0x49BC));
    Script_SetEntryProcedure(0);
}

void Script_ResetLocalVariables(void)
{
    Script_ClearLocalVariables();
}

struct GameStateRamRegions {
    struct GameState active;
    u8 activePadding[0xb00 - sizeof(struct GameState)];
    u8 backup[0xb00];
    u8 variables[0x400];
    u8 backupVariables[0x400];
    u8 localVariables[0x400];
};

// Provisional name: GameState_SelectRamBase

/* Select timer-jittered storage for the game-state regions. */

void GameState_SelectRamBase(void)
{
    u32 timer = *(vu16 *)REG_ADDR_TM3CNT_L;
    u8 *base = (u8 *)((u32)gGameStateStorage & ~(timer >> 16));
    struct GameStateRamRegions *regions;
    base += (timer & 127) * 8;
    regions = (struct GameStateRamRegions *)base;
    gGameState = &regions->active;
    gBackupGameState = regions->backup;
    gGameVariables = regions->variables;
    gBackupGameVariables = regions->backupVariables;
    gScriptLocalVariables = regions->localVariables;
}

void GameState_ClearActiveRegions(void)
{
    Memory_Clear(gGameVariables, 0x400);
    Memory_Clear(gGameState, 0x89C);
}

void GameState_ResetActiveRegions(void)
{
    u16 v = gGameState->unk744;
    Memory_Clear(gGameVariables, 0x400);
    Memory_Clear(&gGameState->positionX, 0x74A);
    gGameState->unk744 = v;
    GameState_BackupActiveRegions();
}

void GameState_BackupActiveRegions(void)
{
    Memory_Copy(gBackupGameState, gGameState, 0x89C);
    Memory_Copy(gBackupGameVariables, gGameVariables, 0x400);
}

void GameState_RestoreActiveRegions(void)
{
    Memory_Copy(gGameState, gBackupGameState, 0x89C);
    Memory_Copy(gGameVariables, gBackupGameVariables, 0x400);
}

void GameState_BackupRegionRange(u8 *p, u32 n)
{
    s32 d = p - (u8 *)gGameState;
    Memory_Copy(gBackupGameState + d, p, n);
}

u8 *GameState_GetBackupRegionPointer(u8 *p)
{
    s32 d = p - (u8 *)gGameState;
    return gBackupGameState + d;
}

void Script_ClearLocalVariables(void)
{
    Memory_Clear(gScriptLocalVariables, 0x400);
}

struct ScriptShortArrayView {
    s16 elements[1];
};

void Script_ReadTypedVariable(u8 *p, s32 descriptor, s32 index, s32 *value)
{
    switch ((descriptor >> 24) & 15) {
        case 9:
            p += index * 4;
            *value = (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
            break;
        case 8:
            p += index * 4;
            *value = (p[1] << 8) | p[0];
            break;
        case 1:
        case 6:
            *value = ((struct ScriptShortArrayView *)p)->elements[index];
            break;
        case 2:
        case 3:
            p += index;
            *value = *p;
            break;
        case 4: {
            u8 *byte;
            u32 mask, bits;
            index += (descriptor >> 16) & 15;
            byte = p + (index >> 3);
            mask = 1 << (index & 7);
            bits = *byte & mask;
            *value = bits != 0;
            break;
        }
    }
}

u8 *Script_DecodeVariableValue(u8 *p, s32 *type, s32 *value)
{
    s32 operandType, elementCount, index;
    u32 descriptor = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
    u8 *base, *end;
    *type = (descriptor >> 24) & SCRIPT_VAR_TYPE_MASK;
    if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_GAME_STATE)
        base = (u8 *)gGameState;
    else if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_LOCAL)
        base = gScriptLocalVariables;
    else
        base = gGameVariables;
    base += descriptor & SCRIPT_VAR_REGION_OFFSET_MASK;
    if (((descriptor >> 24) & SCRIPT_VAR_ADDRESSING_MASK) == SCRIPT_VAR_INDEXED) {
        end = Script_DecodeOperand(p + 4, &operandType, &elementCount);
        end = Script_DecodeOperand(end, &operandType, &index);
    } else {
        index = 0;
        end = p + 4;
    }
    Script_ReadTypedVariable(base, descriptor, index, value);
    return end;
}

struct ScriptWordArrayView {
    s32 elements[1];
};

void Script_WriteTypedVariable(u8 *p, s32 descriptor, s32 index, s32 value)
{
    switch ((descriptor >> 24) & 15) {
        case 9:
            ((struct ScriptWordArrayView *)p)->elements[index] = value;
            break;
        case 8: {
            u8 *q = p + index * 4;
            q[2] = value >> 16;
            q[1] = value >> 8;
            q[0] = value;
            break;
        }
        case 1:
        case 6:
            ((struct ScriptShortArrayView *)p)->elements[index] = value;
            break;
        case 2:
        case 3:
            p[index] = value;
            break;
        case 4: {
            s32 mask;
            index += (descriptor >> 16) & 15;
            p += index >> 3;
            mask = 1 << (index & 7);
            if (value)
                *p |= mask;
            else
                *p &= ~mask;
            break;
        }
    }
}

u8 *Script_AssignVariableOperand(u8 *p, s32 value)
{
    s32 operandType, elementCount, index;
    u32 descriptor = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
    u8 *base, *end;
    if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_GAME_STATE)
        base = (u8 *)gGameState;
    else if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_LOCAL)
        base = gScriptLocalVariables;
    else
        base = gGameVariables;
    base += descriptor & SCRIPT_VAR_REGION_OFFSET_MASK;
    if (((descriptor >> 24) & SCRIPT_VAR_ADDRESSING_MASK) == SCRIPT_VAR_INDEXED) {
        end = Script_DecodeOperand(p + 4, &operandType, &elementCount);
        end = Script_DecodeOperand(end, &operandType, &index);
    } else {
        index = 0;
        end = p + 4;
    }
    Script_WriteTypedVariable(base, descriptor, index, value);
    return end;
}

u8 *Script_DecodeVariableReference(u8 *p, struct ScriptUtilityReference *ref)
{
    s32 type, count, index;
    u8 *end;
    Memory_Copy(ref->descriptor, p, 4);
    if ((ref->descriptor[0] & 0xF0) == 0x20) {
        end = Script_DecodeOperand(p + 4, &type, &count);
        end = Script_DecodeOperand(end, &type, &index);
        ref->count = count;
        ref->index = index;
    } else {
        end = p + 4;
        ref->count = 1;
        ref->index = 0;
    }
    return end;
}

void Script_WriteReferenceValue(struct ScriptUtilityReference *ref, s32 index, s32 value)
{
    u32 descriptor = (ref->descriptor[0] << 24) | (ref->descriptor[1] << 16) |
                     (ref->descriptor[2] << 8) | ref->descriptor[3];
    u8 *base;
    if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_GAME_STATE)
        base = (u8 *)gGameState;
    else if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_LOCAL)
        base = gScriptLocalVariables;
    else
        base = gGameVariables;
    base += descriptor & SCRIPT_VAR_REGION_OFFSET_MASK;
    if (((descriptor >> 24) & SCRIPT_VAR_ADDRESSING_MASK) == SCRIPT_VAR_INDEXED)
        index += ref->index;
    Script_WriteTypedVariable(base, descriptor, index, value);
}

s32 Script_ReadReferenceValue(struct ScriptUtilityReference *ref, s32 index)
{
    s32 value;
    u32 descriptor = (ref->descriptor[0] << 24) | (ref->descriptor[1] << 16) |
                     (ref->descriptor[2] << 8) | ref->descriptor[3];
    u8 *base;
    if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_GAME_STATE)
        base = (u8 *)gGameState;
    else if ((descriptor & SCRIPT_VAR_REGION_MASK) == SCRIPT_VAR_REGION_LOCAL)
        base = gScriptLocalVariables;
    else
        base = gGameVariables;
    base += descriptor & SCRIPT_VAR_REGION_OFFSET_MASK;
    if (((descriptor >> 24) & SCRIPT_VAR_ADDRESSING_MASK) == SCRIPT_VAR_INDEXED)
        index += ref->index;
    Script_ReadTypedVariable(base, descriptor, index, &value);
    return value;
}

u8 *Script_BackupVariableOperand(u8 *p)
{
    struct ScriptUtilityReference ref;
    u8 *bytes = (u8 *)&ref;
    u8 *end, *base;
    s32 index = 0;
    s32 value;
    u32 descriptor;
    end = Script_DecodeVariableReference(p, &ref);
    value = Script_ReadReferenceValue(&ref, 0);
    descriptor = (ref.descriptor[0] << 24) | (ref.descriptor[1] << 16) | (ref.descriptor[2] << 8) |
                 ref.descriptor[3];
    if ((descriptor & 0xF00000) == 0x800000)
        base = gBackupGameState;
    else
        base = gBackupGameVariables;
    base += descriptor & 0xFFFF;
    if (((descriptor >> 24) & 0xF0) == 0x20)
        index += *(u16 *)(bytes + 6);
    Script_WriteTypedVariable(base, descriptor, index, value);
    return end;
}

s32 Script_ReadBackupVariableOperand(u8 *p)
{
    struct ScriptUtilityReference ref;
    u8 *bytes = (u8 *)&ref;
    s32 value;
    u8 *base;
    s32 index = 0;
    u32 descriptor;
    Script_DecodeVariableReference(p, &ref);
    descriptor = (ref.descriptor[0] << 24) | (ref.descriptor[1] << 16) | (ref.descriptor[2] << 8) |
                 ref.descriptor[3];
    if ((descriptor & 0xF00000) == 0x800000)
        base = gBackupGameState;
    else
        base = gBackupGameVariables;
    base += descriptor & 0xFFFF;
    if (((descriptor >> 24) & 0xF0) == 0x20)
        index += *(u16 *)(bytes + 6);
    Script_ReadTypedVariable(base, descriptor, index, &value);
    return value;
}

u8 *GameState_GetBackupStateBase(void)
{
    return gBackupGameState;
}

u8 *GameState_GetBackupVariableBase(void)
{
    return gBackupGameVariables;
}

s32 Div(s32, s32);

void Script_ConvertTextToShiftJis(u8 *output, u8 *input)
{
    u8 *src = input;
    u8 *dest = output;
    while (*src) {
        if (*src & 0x80) {
            s32 row = *src - 0x80;
            s32 column = src[1];
            s32 adjusted;
            src++;
            if (row & 1) {
                adjusted = column - 0x61;
                if (adjusted > 0x7E)
                    adjusted++;
            } else
                adjusted = column - 2;
            row = Div(row - SCRIPT_JIS_FIRST_ROW, 2) + SCRIPT_SJIS_FIRST_LEAD_BYTE;
            if (row > SCRIPT_SJIS_LAST_LOW_LEAD_BYTE)
                row += SCRIPT_SJIS_LEAD_BYTE_GAP;
            dest[0] = row;
            dest[1] = adjusted;
            dest++;
        } else
            *dest = *src;
        if (src[0] == '\r' && src[1] == '\n')
            src++;
        src++;
        dest++;
    }
    *dest = 0;
}

u8 *Script_SelectConditionalBlock(u8 *p)
{
    s32 type, condition, block;
condition_next:
    p = Script_DecodeOperand(p, &type, &condition);
block_next:
    p = Script_DecodeOperand(p, &type, &block);
    if (condition)
        return (u8 *)block;
    p = Script_DecodeOperand(p, &type, &condition);
    if (p) {
        type >>= 16;
        p = (u8 *)condition;
        if (type == 'e') {
            condition = 1;
            goto block_next;
        }
        if (type == 'i')
            goto condition_next;
    }
    return 0;
}

u32 Script_ExecuteIf(u8 *p)
{
    u8 *r = Script_SelectConditionalBlock(p);
    if (r != 0)
        return Script_ExecuteBlock(r, 0, 0);
    return 0;
}

s32 Script_ExecuteSwitch(u8 *p)
{
    s32 type, value, block = 0;
    Script_SetPc(Script_DecodeOperand(p, &type, &value));
    for (;;) {
        s32 option = Script_ReadNextKeyword();
        if (!option)
            return 0;
        if (option == 'c') {
            if (Script_GetValue() != value)
                continue;
            Script_DecodeOperand(Script_GetPc(), &type, &block);
            break;
        }
        if (option == 'd') {
            Script_DecodeOperand(Script_GetPc(), &type, &block);
            break;
        }
    }
    return Script_ExecuteBlock((u8 *)block, 0, 0);
}

s32 Script_SetResultFromOperand(u8 *p)
{
    s32 a, b;
    Script_DecodeOperand(p, &a, &b);
    gScriptVm.result = b;
    return 0;
}

s32 Script_ExecuteReturn(void)
{
    u8 *p = Script_GetPc();
    if (p)
        gScriptVm.result = Script_GetValue();
    else
        gScriptVm.result = 0;
    return 1;
}

s32 Script_ExecutePrint(u8 *p)
{
    u8 buffer[512];
    s32 type, value;
    while (p) {
        p = Script_DecodeOperand(p, &type, &value);
        if (!type)
            break;
        if (type == 7)
            Script_ConvertTextToShiftJis(buffer, (u8 *)value);
        else if (type == 14) {
            u8 *q = (u8 *)value;
            while (*q)
                q++;
        }
    }
    return 0;
}

s32 Script_CallFromOperands(void)
{
    s32 values[16], type, value;
    struct ScriptUtilityArguments args;
    s32 id = Script_GetValue();
    u8 *p = Script_GetPc();
    s32 count = 0;
    while (p) {
        p = Script_DecodeOperand(p, &type, &value);
        if (!type)
            break;
        values[count++] = value;
    }
    args.count = count;
    args.values = values;
    return Script_Call(id, &args);
}

static struct ScriptCommandEntry sScriptBuiltinCommands[] = {
    {0x0D86, Script_ExecuteIf},
    {0x4A6F, Script_ExecuteSwitch},
    {0x64C0, Script_SetResultFromOperand},
    {0x121F, Script_CallFromOperands},
    {0xCD3A, Script_ExecuteReturn},
    {0xB96E, Script_ExecutePrint},
};

void Script_RegisterBuiltinCommands(void)
{
    gScriptCommandTable.next = 0;
    gScriptCommandTable.count =
        Div(sizeof(sScriptBuiltinCommands), sizeof(sScriptBuiltinCommands[0]));
    gScriptCommandTable.entries = sScriptBuiltinCommands;
    Script_RegisterCommandTable(&gScriptCommandTable);
}

s32 Mod(s32, s32);

s32 Script_ApplyOperator(u32 operation, s32 left, s32 right)
{
    switch (operation) {
        case 1:
            return -right;
        case 2:
            return !right;
        case 3:
            return ~right;
        case 4:
            return left + right;
        case 5:
            return left - right;
        case 6:
            return left * right;
        case 7:
            return Div(left, right);
        case 8:
            return Mod(left, right);
        case 9:
            return left << right;
        case 10:
            return (u32)left >> right;
        case 11:
            return left == right;
        case 12:
            return left != right;
        case 13:
            return left < right;
        case 14:
            return left <= right;
        case 15:
            return left > right;
        case 16:
            return left >= right;
        case 17:
            return left | right;
        case 18:
            return left & right;
        case 19:
            return left ^ right;
        case 20:
            return left || right;
        case 21:
            return left && right;
        case 23:
            return right;
        default:
            return 0;
    }
}

struct Slot {
    s32 value;
    u8 *reference;
};

struct Frame {
    struct Slot stack[8];
    s32 type, value;
};

u32 Script_EvalExpression(u8 *p)
{
    struct Frame frame;
    struct Slot *slot = frame.stack - 1;
    for (;;) {
        frame.type = *p;
        if ((frame.type & 0xE0) == 0xA0) {
            s32 op = frame.type & ~0xE0;
            slot--;
            if (!op)
                return slot[1].value;
            if (op == 0x16) {
                u8 *reference = slot->reference;
                u32 type = *reference;
                u32 category = type & 0xF0;
                struct Slot *target = slot;
                if (category == 0x90)
                    Script_SetStackArgument(type & 15, slot[1].value);
                else
                    Script_AssignVariableOperand(reference, slot[1].value);
                target->value = slot[1].value;
            } else {
                slot->value = Script_ApplyOperator(op, slot->value, slot[1].value);
                slot->reference = 0;
            }
            p++;
        } else {
            slot[1].reference = p;
            p = Script_DecodeOperand(p, &frame.type, &frame.value);
            if (frame.type == 0x80) {
                Script_ExecuteBlock((u8 *)frame.value, 0, 0);
                slot[1].value = gScriptVm.result;
            } else
                slot[1].value = frame.value;
            slot++;
        }
    }
}

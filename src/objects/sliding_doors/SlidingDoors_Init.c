#include "engine/heap_memory.h"
#include "objects/sliding_doors/scene_object_controller.h"
void ResourceRegistry_RegisterResource(u32, void *, u32);

// confidence=low: loads the animation resources of the scene object manager and allocates its slot pool.
s32 SlidingDoors_Init(struct SceneObjPool *p, s32 messageId, s32 unused)
{
    s32 i;
    p->messageId = messageId;
    p->count = p->selection = 0;
    p->separatePalettes = Script_GetKeywordValue('e', 1);
    if (p->separatePalettes) {
        p->paletteAnimationData[0] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[1] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[2] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[3] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[4] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[5] = Heap_Alloc(sizeof(p->animationData[0]));
        p->paletteAnimationData[6] = Heap_Alloc(sizeof(p->animationData[0]));
        if (!p->paletteAnimationData[0] || !p->paletteAnimationData[1] ||
            !p->paletteAnimationData[2] || !p->paletteAnimationData[3] ||
            !p->paletteAnimationData[4] || !p->paletteAnimationData[5] ||
            !p->paletteAnimationData[6]) {
            Task_Kill(p);
            return -1;
        }
        Memory_Clear(p->paletteAnimationData[0], sizeof(p->animationData[0]));
        Memory_Clear(p->paletteAnimationData[1], sizeof(p->animationData[0]));
        Memory_Clear(p->paletteAnimationData[3], sizeof(p->animationData[0]));
        Memory_Clear(p->paletteAnimationData[4], sizeof(p->animationData[0]));
        Memory_Clear(p->paletteAnimationData[5], sizeof(p->animationData[0]));
        Memory_Clear(p->paletteAnimationData[6], sizeof(p->animationData[0]));
    } else {
        p->paletteAnimationData[0] = NULL;
        p->paletteAnimationData[1] = NULL;
        p->paletteAnimationData[2] = NULL;
        p->paletteAnimationData[3] = NULL;
        p->paletteAnimationData[4] = NULL;
        p->paletteAnimationData[5] = NULL;
        p->paletteAnimationData[6] = NULL;
    }
    if (Script_SeekToKeyword('d')) {
        for (i = 0; i <= 4; i++) {
            u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7ACD;
            if (!AnimData_Load(&p->animationData[0][i], id))
                return -1;
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[0][i], 0x7ACD))
                return -1;
        }
    }
    if (Script_SeekToKeyword('k')) {
        for (i = 0; i <= 4; i++) {
            u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7AD3;
            if (!AnimData_Load(&p->animationData[2][i], id))
                return -1;
            if (p->separatePalettes) {
                AnimData_Load(&p->paletteAnimationData[0][i], id);
                AnimData_Load(&p->paletteAnimationData[1][i], id);
                AnimData_Load(&p->paletteAnimationData[2][i], id);
                AnimData_Load(&p->paletteAnimationData[3][i], id);
                AnimData_Load(&p->paletteAnimationData[4][i], id);
                AnimData_Load(&p->paletteAnimationData[5][i], id);
                AnimData_Load(&p->paletteAnimationData[6][i], id);
            }
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[2][i], 0x7AD3))
                return -1;
        }
    }
    if (Script_SeekToKeyword('S')) {
        u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7AD2;
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[1][i], id))
                return -1;
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[1][i], 0x7AD2))
                return -1;
        }
    }
    if (Script_SeekToKeyword('b')) {
        for (i = 0; i <= 4; i++) {
            u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7AEE;
            if (!AnimData_Load(&p->animationData[3][i], id))
                return -1;
            if (!AnimData_Load(&p->animationData[4][i], id))
                return -1;
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[3][i], 0x7AD3))
                return -1;
            if (!AnimData_Load(&p->animationData[4][i], 0x7AD3))
                return -1;
        }
    }
    if (Script_SeekToKeyword('s')) {
        for (i = 0; i <= 4; i++) {
            u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7AF3;
            if (!AnimData_Load(&p->animationData[5][i], id))
                return -1;
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[5][i], 0x7AF3))
                return -1;
        }
    }
    if (Script_SeekToKeyword('u')) {
        for (i = 0; i <= 4; i++) {
            u32 id = Script_GetPc() ? (u16)Script_GetValue() : 0x7AF3;
            if (!AnimData_Load(&p->animationData[6][i], id))
                return -1;
        }
    } else {
        for (i = 0; i <= 4; i++) {
            if (!AnimData_Load(&p->animationData[6][i], 0x7AF3))
                return -1;
        }
    }
    p->capacity = Script_GetKeywordValue('m', 0x10);
    p->slots = Heap_Alloc(p->capacity * sizeof(*p->slots));
    Memory_Clear(p->slots, p->capacity * sizeof(*p->slots));
    Memory_Fill16Reverse(p->primary, sizeof(p->primary) / sizeof(p->primary[0]), 0);
    ResourceRegistry_RegisterResource(0x85E6, p, 0);
    return 0;
}

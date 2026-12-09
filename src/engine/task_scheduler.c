#include "engine/task_scheduler.h"
#include "engine/engine_globals.h"
#include "engine/video/render.h"

static u32 sTaskListsInit[] = {0, 0, 0, 0,   0, 0, 0, 0,   0, 1, 0, 7, 0, 7,
                               0, 1, 0, 0xF, 0, 7, 0, 0xF, 0, 1, 0, 0, 0, 0};

void TaskSystem_InitLists(void)
{
    DmaCopy32(3, sTaskListsInit, gTaskLists, sizeof(gTaskLists));
}

void Task_LinkToPriorityList(struct RuntimeTask *task)
{
    struct TaskList *list = &gTaskLists[task->priority];
    struct RuntimeTask *head = list->head;
    if (head != 0)
        head->prev = task;
    task->next = head;
    list->head = task;
}

void Task_UnlinkFromPriorityList(struct RuntimeTask *task)
{
    struct TaskList *list = &gTaskLists[task->priority];
    struct RuntimeTask *prev = task->prev;
    struct RuntimeTask *next = task->next;
    if (prev != 0)
        prev->next = next;
    else
        list->head = next;
    if (next != 0)
        next->prev = prev;
}

struct RuntimeTask *Heap_Alloc(u32);

void Memory_Clear(struct RuntimeTask *, u32);

void Task_LinkToPriorityList(struct RuntimeTask *);

struct RuntimeTask *Task_Create(u32 priority, u32 bytes)
{
    struct RuntimeTask *task = Heap_Alloc(bytes);
    if (task == 0)
        return 0;
    Memory_Clear(task, bytes);
    task->priority = priority;
    if (gNextTaskId == 0)
        gNextTaskId++;
    task->id = gNextTaskId;
    gNextTaskId++;
    Task_LinkToPriorityList(task);
    return task;
}

struct RuntimeTask *Heap_AllocFromEnd(u32);

struct RuntimeTask *Task_CreateFromHeapEnd(u32 priority, u32 bytes)
{
    struct RuntimeTask *task = Heap_AllocFromEnd(bytes);
    if (task == 0)
        return 0;
    Memory_Clear(task, bytes);
    task->priority = priority;
    if (gNextTaskId == 0)
        gNextTaskId++;
    task->id = gNextTaskId;
    gNextTaskId++;
    Task_LinkToPriorityList(task);
    return task;
}

void Task_SetCallbacks(struct RuntimeTask *task, void (*a)(struct RuntimeTask *),
                       void (*b)(struct RuntimeTask *))
{
    task->update = a;
    task->destroy = b;
}

void Task_UnlinkFromPriorityList(struct RuntimeTask *);

void Heap_Free(struct RuntimeTask *);

void TaskSystem_RunFrame(void)
{
    struct TaskList *list = gTaskLists;
    s32 i;
    for (i = 0; i <= 13; i++, list++) {
        if (!(gEnginePauseFlags & list->pauseMask)) {
            struct RuntimeTask *task = list->head;
            while (task) {
                struct RuntimeTask *following = task->next;
                if (!(task->flags & 1)) {
                    if (task->update)
                        task->update(task);
                } else {
                    if (task->destroy)
                        task->destroy(task);
                    Task_UnlinkFromPriorityList(task);
                    Heap_Free(task);
                }
                task = following;
            }
        }
    }
}

s32 Task_Kill(struct RuntimeTask *task)
{
    task->flags |= 1;
    return 0;
}

s32 Callback_InvokeActor(void *arg, void *function);

s32 Task_TryDestroy(struct RuntimeTask *task)
{
    s32 result;
    if (task->destroy != NULL)
        result = Callback_InvokeActor(task, task->destroy);
    else
        result = 0;
    if (result >= 0) {
        task->destroy = NULL;
        task->flags |= 1;
    }
    return result;
}

s32 Task_Kill(struct RuntimeTask *);

void TaskSystem_KillBelowPersistenceLevel(s32 level)
{
    struct TaskList *list = gTaskLists;
    s32 i;

    for (i = 0; i <= 13; i++, list++) {
        struct RuntimeTask *task;
        for (task = list->head; task != 0; task = task->next) {
            /* unk16 is the persistence level in the shared task header. */
            if (task->unk16 < level)
                Task_Kill(task);
        }
    }
}

struct RuntimeTask *Task_FindById(u16 id)
{
    struct TaskList *list = gTaskLists;
    s32 i;

    for (i = 0; i <= 13; i++, list++) {
        struct RuntimeTask *task;
        for (task = list->head; task != 0; task = task->next) {
            if (task->id == id)
                return task;
        }
    }
    return 0;
}

/* Task_KillById: Finds a task by ID and marks it for destruction or returns -1 if absent. */

struct RuntimeTask *Task_FindById(u16);

s32 Task_KillById(u16 id)
{
    struct RuntimeTask *task = Task_FindById(id);
    if (task == 0)
        return -1;
    return Task_Kill(task);
}

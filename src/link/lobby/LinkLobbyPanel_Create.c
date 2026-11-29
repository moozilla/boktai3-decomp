#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "link/lobby/record_menu.h"

s32 RecordMenu_Initialize(struct RecordMenu *);
void LinkLobbyPanel_OnTaskUpdate(void *);
void LinkLobbyPanel_OnTaskDestroy(void *);

struct RecordMenu *LinkLobbyPanel_Create(void)
{
    struct RecordMenu *p;
    if (gActiveRecordMenu != 0)
        return gActiveRecordMenu;
    p = Task_Create(0xb, sizeof(struct RecordMenu));
    if (p != 0) {
        Task_SetCallbacks(p, LinkLobbyPanel_OnTaskUpdate, LinkLobbyPanel_OnTaskDestroy);
        if (RecordMenu_Initialize(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

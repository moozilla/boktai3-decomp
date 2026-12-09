#include "global.h"
#include "player/player.h"
#include "player/attack/weapon_cue.h"
void ActionRecord_CopyFromEntry(void *, void *);

s32 Player_HasWeaponComboEntry(struct Player *p)
{
    struct PlayerActionDescriptor descriptor;
    const struct WeaponCueRecord *record;
    s32 offset;

    if (p->actionResetCounter <= 3) {
        ActionRecord_CopyFromEntry(p->statModifierContext.actionEntry, &descriptor);
        record = &gWeaponCueRecords[descriptor.comboRecord];
        /* The kind byte starts the next phase of the packed record. */
        offset = p->actionResetCounter * sizeof(struct WeaponCuePhase) +
                 (sizeof(struct WeaponCueRecord) - sizeof(record->phases)) +
                 sizeof(struct WeaponCuePhase);
        if (((const u8 *)record)[offset] != 0)
            return TRUE;
    }
    return FALSE;
}

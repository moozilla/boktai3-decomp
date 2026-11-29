#include "objects/bouncing_bombs/bouncing_object.h"
#include "engine/word_flags.h"
void BouncingBomb_HandleTimerContact(struct BouncingContact *contact, void *unused, void *context)
{
    struct BouncingObject *object = context;

    if (WordFlags_Test(&contact->flags, 4)) {
        object->timer = 0;
    } else if (contact->flags & 8) {
        if (object->timer > 89)
            object->timer = object->initialTimer;
    }
}

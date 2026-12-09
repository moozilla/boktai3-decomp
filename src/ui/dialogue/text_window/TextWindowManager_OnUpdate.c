#include "global.h"
#include "engine/ram.h"
#include "ui/dialogue/text_window.h"
#include "ui/dialogue/text_window_manager.h"

void TextState_ClearSelectedChoices(struct MessagePlaybackState *);
void TextState_RunSelectedProcedures(struct MessagePlaybackState *);
int TextWindow_Refresh(int, int);
void sub_08249240(struct WindowManager *, struct TextWindow *, void *);

int TextWindowManager_OnUpdate(struct WindowManager *manager)
{
    struct TextWindow *window = manager->head;

    while (window) {
        struct TextWindow *previous = window->previous;

        TextState_ClearSelectedChoices(&window->text);
        if (window->symbol >= 0)
            TextWindow_Refresh(window->id, window->symbol);
        if (window->callback)
            sub_08249240(manager, window, window->callback);
        TextState_RunSelectedProcedures(&window->text);
        window = previous;
    }
    return 0;
}

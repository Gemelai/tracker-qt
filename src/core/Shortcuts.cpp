#include "Shortcuts.h"
#include "window/TrackerWindow.h"
#include "view/PoseView.h"

#include <QShortcut>

void Shortcuts::install(TrackerWindow *window)
{
    // Navigation
    new QShortcut(QKeySequence("Alt+Up"), window, SLOT(goUp()));
    new QShortcut(QKeySequence("Backspace"), window, SLOT(goBack()));
    new QShortcut(QKeySequence("Alt+Left"), window, SLOT(goBack()));
    new QShortcut(QKeySequence("Alt+Right"), window, SLOT(goForward()));
    new QShortcut(QKeySequence("Alt+Home"), window, SLOT(goHome()));

    // File operations
    new QShortcut(QKeySequence("F2"), window, SLOT(editName()));
    new QShortcut(QKeySequence("Alt+I"), window, SLOT(getInfo()));

    // View
    new QShortcut(QKeySequence("Ctrl+1"), window, SLOT(setIconViewMode()));
    new QShortcut(QKeySequence("Ctrl+2"), window, SLOT(setMiniIconViewMode()));
    new QShortcut(QKeySequence("Ctrl+3"), window, SLOT(setListViewMode()));

    // Focus path bar
    new QShortcut(QKeySequence("Ctrl+L"), window, [window] {
        // TODO: focus navigator bar
    });
}

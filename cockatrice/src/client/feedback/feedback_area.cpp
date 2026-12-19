#include "feedback_area.h"

#include <QCoreApplication>

namespace
{
FeedbackArea makeArea(const char *id, const char *label)
{
    return FeedbackArea{.id = QString::fromLatin1(id), .label = QCoreApplication::translate("FeedbackArea", label)};
}
} // namespace

const QList<FeedbackArea> &FeedbackArea::catalog()
{
    static const QList<FeedbackArea> areas = {
        // Feature-intro surfaces (FeatureIntro::catalog()): keep those ids in sync.
        makeArea("game", "Game"),
        makeArea("deck-storage", "Deck storage"),
        // The rest of the app's visible areas.
        makeArea("connection", "Connecting to a server"),
        makeArea("deck-editor", "Deck editor"),
        makeArea("card-database", "Card database / Oracle"),
        makeArea("settings", "Settings"),
        makeArea("appearance", "Appearance and theme"),
        makeArea("chat", "Chat and social"),
        makeArea("other", "Other"),
    };
    return areas;
}

#include "feature_intro_service.h"

#include "feature_intro_planner.h"

#include <QDateTime>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>

namespace
{
qint64 nowEpoch()
{
    return QDateTime::currentSecsSinceEpoch();
}
} // namespace

FeatureIntroService::FeatureIntroService(FeatureIntroSettings &settings,
                                         CardsDisplaySettings &cards,
                                         VisualDeckStorageSettings &visualDeckStorage,
                                         ShortcutsSettings &shortcuts,
                                         QObject *parent)
    : QObject(parent), featureIntroSettings(settings), cards(cards), visualDeckStorage(visualDeckStorage),
      shortcuts(shortcuts)
{
}

void FeatureIntroService::seed(const QString &previousVersion, const QString &currentVersion)
{
    const QList<FeatureIntro> &catalog = FeatureIntro::catalog();

    QHash<QString, FeatureIntroState> known;
    for (const QString &id : featureIntroSettings.getKnownIds()) {
        if (const auto state = featureIntroSettings.getState(id)) {
            known.insert(id, *state);
        }
    }

    QSet<QString> configured;
    for (const FeatureIntro &intro : catalog) {
        if (isConfigured(intro.id)) {
            configured.insert(intro.id);
        }
    }

    const FeatureIntroPlan plan = FeatureIntroPlan::create(catalog, known, configured, previousVersion, currentVersion);
    if (!plan.writes.isEmpty()) {
        // One sync: a crash must not leave half the catalog seeded.
        featureIntroSettings.setStates(plan.writes);
    }
}

QList<FeatureIntro> FeatureIntroService::pendingFor(const QString &surface)
{
    QList<FeatureIntro> due;

    if (!featureIntroSettings.getGlobalEnabled()) {
        return due;
    }

    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        const auto state = featureIntroSettings.getState(intro.id);
        if (!state || state->decision != FeatureIntroDecision::Pending) {
            continue;
        }

        // Only where the change is visible. An entry with no surface applies
        // anywhere, which is reserved for a change with no screen of its own.
        if (!intro.surface.isEmpty() && intro.surface != surface) {
            continue;
        }

        if (isConfigured(intro.id)) {
            // Configured since it was queued: answer it for them instead of asking.
            featureIntroSettings.setState(intro.id, FeatureIntroState{.decision = FeatureIntroDecision::Skipped,
                                                                      .revision = intro.revision,
                                                                      .decidedAt = nowEpoch()});
            continue;
        }

        due.append(intro);
    }

    return due;
}

bool FeatureIntroService::isUnseen(const QString &id) const
{
    const FeatureIntro *intro = FeatureIntro::find(id);
    const auto state = featureIntroSettings.getState(id);
    return intro != nullptr && state && state->decision == FeatureIntroDecision::Pending &&
           state->shownRevision < intro->revision;
}

void FeatureIntroService::markShown(const QString &id)
{
    const FeatureIntro *intro = FeatureIntro::find(id);
    if (intro == nullptr) {
        return;
    }
    featureIntroSettings.setShownRevision(id, intro->revision);
}

std::optional<FeatureIntroState> FeatureIntroService::stateFor(const QString &id) const
{
    return featureIntroSettings.getState(id);
}

FeatureIntroDecision FeatureIntroService::decisionFor(const QString &id) const
{
    const auto state = featureIntroSettings.getState(id);
    return state ? state->decision : FeatureIntroDecision::Baseline;
}

bool FeatureIntroService::isNew(const QString &id) const
{
    return isNew(featureIntroSettings, id);
}

bool FeatureIntroService::isNew(const FeatureIntroSettings &settings, const QString &id)
{
    // The switch covers the passive surfaces too: an unchecked "tell me about new
    // features" must clear the badges and the "New" chips, not just the glyph.
    if (!settings.getGlobalEnabled()) {
        return false;
    }
    const auto state = settings.getState(id);
    return state && state->decision == FeatureIntroDecision::Pending;
}

bool FeatureIntroService::isConfigured(const QString &id) const
{
    const FeatureIntroHandlers handlers = FeatureIntroHandlers::forId(id, cards, visualDeckStorage, shortcuts);
    return handlers.isConfigured && handlers.isConfigured();
}

bool FeatureIntroService::isAlternativeActive(const QString &id) const
{
    const FeatureIntroHandlers handlers = FeatureIntroHandlers::forId(id, cards, visualDeckStorage, shortcuts);
    return handlers.isAlternativeActive && handlers.isAlternativeActive();
}

FeatureIntroAction FeatureIntroService::decide(const QString &id, FeatureIntroDecision decision)
{
    const FeatureIntro *intro = FeatureIntro::find(id);
    if (!intro) {
        return {};
    }

    const FeatureIntroHandlers handlers = FeatureIntroHandlers::forId(id, cards, visualDeckStorage, shortcuts);
    FeatureIntroAction undo;

    if (decision == FeatureIntroDecision::Accepted) {
        // Undoing a decline restores the values the decline replaced, exactly, as
        // long as the process that made it is still running. A restart leaves only
        // the shipped default, which is what applyAccept writes.
        auto kept = declinedUndo.find(id);
        if (kept != declinedUndo.end()) {
            const FeatureIntroAction restore = kept.value();
            declinedUndo.erase(kept);
            if (restore) {
                restore();
                // The undo of accepting is declining again, but only as a value:
                // applying it here would put both triggers back to Off while the
                // state below records Accepted.
                if (handlers.applyDecline) {
                    const FeatureIntroAction declineAgain = handlers.applyDecline;
                    undo = [declineAgain] { declineAgain(); };
                }
            }
        } else if (handlers.applyAccept) {
            undo = handlers.applyAccept();
        }
    } else if (decision == FeatureIntroDecision::Declined) {
        if (handlers.applyDecline) {
            undo = handlers.applyDecline();
            if (undo) {
                declinedUndo.insert(id, undo);
            }
        }
    }

    featureIntroSettings.setState(
        id, FeatureIntroState{.decision = decision, .revision = intro->revision, .decidedAt = nowEpoch()});
    return undo;
}

bool FeatureIntroService::isGlobalEnabled() const
{
    return featureIntroSettings.getGlobalEnabled();
}

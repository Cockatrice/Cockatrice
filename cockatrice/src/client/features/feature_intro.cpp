#include "feature_intro.h"

const QList<FeatureIntro> &FeatureIntro::catalog()
{
    static const QList<FeatureIntro> entries = {};
    return entries;
}

const FeatureIntro *FeatureIntro::find(const QString &id)
{
    for (const FeatureIntro &intro : catalog()) {
        if (intro.id == id) {
            return &intro;
        }
    }
    return nullptr;
}

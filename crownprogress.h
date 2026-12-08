#ifndef CROWNPROGRESS_H
#define CROWNPROGRESS_H

#include <QList>
#include <QMap>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariant>

class QSettings;

namespace CrownProgress {

enum class Element { Fire, Water, Thunder, Ice, Dragon };

struct Monster {
    // Keep this stable: it names both the saved crown keys and the icon file.
    QString id;
    QString name;
    int requiredHunterRank;
    QString huntName;
    QList<const char *> locations;
    QList<Element> bestElements;
    const char *huntPrerequisite = nullptr;
    bool hasSmallCrown = true;

    QString iconPath() const;
    QStringList locationNames() const;
};

extern const QList<Monster> roster;

enum class Size { Small, Large };

struct LegacyCrown {
    int index;
    Size size;
    QString previousId;
    QString updatedId;
};

struct LegacyProgress {
    QMap<QString, QVariant> original;
    QList<LegacyCrown> earned;
};

QSettings openSettings();
QString crownKey(const QString &id, Size size);
QPair<bool, bool> loadCrowns(const QString &id, bool hasSmallCrown);
bool saveCrowns(const QString &id, bool hasSmallCrown, QPair<bool, bool> crowns);
bool resetCrowns();
bool darkModeEnabled();
bool saveDarkMode(bool enabled);
bool needsMigration(const QSettings &settings);
LegacyProgress readLegacyProgress(const QSettings &settings);
bool migrate(QSettings &settings, const LegacyProgress &legacy, const QStringList &assignments);

}

#endif

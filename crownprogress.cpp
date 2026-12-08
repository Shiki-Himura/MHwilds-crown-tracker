#include "crownprogress.h"

#include <QSettings>
#include <QCoreApplication>

#include <iterator>

namespace CrownProgress {

namespace {
constexpr auto Plains = QT_TRANSLATE_NOOP("MonsterLocations", "Windward Plains");
constexpr auto Forest = QT_TRANSLATE_NOOP("MonsterLocations", "Scarlet Forest");
constexpr auto Basin = QT_TRANSLATE_NOOP("MonsterLocations", "Oilwell Basin");
constexpr auto Cliffs = QT_TRANSLATE_NOOP("MonsterLocations", "Iceshard Cliffs");
constexpr auto Wyveria = QT_TRANSLATE_NOOP("MonsterLocations", "Ruins of Wyveria");
constexpr auto Hollow = QT_TRANSLATE_NOOP("MonsterLocations", "Wounded Hollow (HR 100+)");
}

// This list controls display order only. Legacy saves use their own frozen slot map.
// Rank applies to the named hunt, not to every quest or free-roam encounter.
// Element picks use peak normal hitzones; Arkveld uses charged chains because its normal values tie.
const QList<Monster> roster = {
    {"ajarakan", "Ajarakan", 4, "Ajarakan Ablaze", {Basin, Wyveria}, {Element::Water}},
    {"alpha-doshaguma", "Alpha-Doshaguma", 2, "Pinnacle of the Pack", {Plains},
     {Element::Fire, Element::Thunder}, nullptr, false},
    {"arkveld", "Arkveld", 40, "Awaking From a Dream", {Plains, Forest, Basin, Cliffs, Wyveria}, {Element::Dragon}},
    {"balahara", "Balahara", 2, "Balahara of the Sandsea", {Plains}, {Element::Thunder}},
    {"blangonga", "Blangonga", 9, "Blangonga Excursion", {Cliffs}, {Element::Fire}},
    {"chatacabra", "Chatacabra", 1, "Beware the Chatacabra", {Plains}, {Element::Thunder}},
    {"congalala", "Congalala", 2, "Drive Off the Congalala!", {Forest, Wyveria}, {Element::Fire}},
    {"doshaguma", "Doshaguma", 2, "Forest Outlaw", {Plains, Forest, Wyveria}, {Element::Fire, Element::Thunder}},
    {"gore-magala", "Gore-Magala", 30, "Misty Depths", {Cliffs}, {Element::Dragon}},
    {"gravios", "Gravios", 9, "Armor Like a Mountain", {Basin, Wyveria}, {Element::Water}},
    {"guardian-doshaguma", "Guardian Doshaguma", 5, "Pallid Beast's Lament", {Wyveria}, {Element::Dragon}},
    {"guardian-ebony-odogaron", "G. Ebony-Odogaron", 6, "Red Eyes in the Night", {Wyveria}, {Element::Water}},
    {"guardian-fulgur-anjanath", "G. Fulgur-Anjanath", 20, "Thundering Flowers", {Wyveria}, {Element::Ice}},
    {"guardian-rathalos", "G. Rathalos", 5, "His Eternal Reign", {Wyveria}, {Element::Dragon}},
    {"gypceros", "Gypceros", 9, "Mysterious Poison", {Plains, Basin, Cliffs, Wyveria}, {Element::Fire}},
    {"hirabami", "Hirabami", 4, "Fight or Flight", {Cliffs, Wyveria}, {Element::Fire, Element::Thunder}},
    {"lagiacrus", "Lagiacrus", 31, "The Sea-Born Lord", {Forest, Hollow}, {Element::Fire},
     QT_TRANSLATE_NOOP("MainWindow", "First complete A World Turned Upside Down and Forest Doshaguma.")},
    {"lala-barina", "Lala-Barina", 2, "A Stage of Rose and Thorn", {Forest, Wyveria}, {Element::Fire}},
    {"mizutsune", "Mizutsune", 21, "Spirit in the Moonlight", {Forest}, {Element::Thunder, Element::Dragon},
     QT_TRANSLATE_NOOP("MainWindow", "First complete Kanya's first fishing side mission, then talk to her in the Scarlet Forest.")},
    {"nerscylla", "Nerscylla", 4, "The Quiet, Cunning Assassin", {Basin, Cliffs, Wyveria}, {Element::Fire}},
    {"nu-udra", "Nu-Udra", 4, "The Black Flame Manifests", {Basin}, {Element::Water}},
    {"quematrice", "Quematrice", 1, "Hot on Their Tails", {Plains, Wyveria}, {Element::Water}},
    {"rathalos", "Rathalos", 9, "King of the Skies", {Forest, Basin, Wyveria}, {Element::Dragon}},
    {"rathian", "Rathian", 9, "All Hail the Queen", {Plains, Forest, Basin}, {Element::Dragon}},
    {"rey-dau", "Rey-Dau", 3, "A Merciless Glare", {Plains}, {Element::Ice}},
    {"rompopolo", "Rompopolo", 3, "A Fuse Ignited", {Basin}, {Element::Water}},
    {"seregios", "Seregios", 31, "1000 Shimmering Swords", {Plains, Wyveria}, {Element::Thunder},
     QT_TRANSLATE_NOOP("MainWindow", "First complete A World Turned Upside Down.")},
    {"uth-duna", "Uth-Duna", 3, "A Feast in the Deep", {Forest}, {Element::Thunder}},
    {"xu-wu", "Xu-Wu", 6, "A Hunter in the Void", {Wyveria}, {Element::Ice}},
    {"yian-kut-ku", "Yian-Kut-Ku", 8, "Lured by Abundance", {Forest, Cliffs}, {Element::Ice}},
};

QString Monster::iconPath() const
{
    return QStringLiteral(":/icons/MHWilds_Icons/%1.png").arg(id);
}

QStringList Monster::locationNames() const
{
    QStringList names;
    for (const auto location : locations)
        names.append(QCoreApplication::translate("MonsterLocations", location));
    return names;
}

namespace {

constexpr auto migratedKey = "migration/indexedCrownsComplete";
constexpr auto backupPrefix = "legacyCrownBackup/";
constexpr auto darkModeKey = "appearance/darkMode";

// Old saves stored slot numbers without a roster version. Only the suffix changed,
// and both versions still displayed just 27 slots.
constexpr const char *originalIds[] = {
    "ajarakan", "alpha-doshaguma", "arkveld", "balahara", "blangonga", "chatacabra",
    "congalala", "doshaguma", "gore-magala", "gravios", "guardian-ebony-odogaron",
    "guardian-fulgur-anjanath", "guardian-rathalos", "gypceros", "hirabami",
    "lala-barina", "mizutsune", "nerscylla", "nu-udra", "quematrice", "rathalos",
    "rathian", "rey-dau", "rompopolo", "uth-duna", "xu-wu", "yian-kut-ku",
};
constexpr const char *updatedIds[] = {
    "lagiacrus", "lala-barina", "mizutsune", "nerscylla", "nu-udra", "quematrice",
    "rathalos", "rathian", "rey-dau", "rompopolo", "seregios", "uth-duna",
};
constexpr int firstChangedIndex = 15;
static_assert(std::size(originalIds) == firstChangedIndex + std::size(updatedIds));

}

QSettings openSettings()
{
    return QSettings(QSettings::defaultFormat(), QSettings::UserScope, "Shiki", "CrownTracker");
}

QString crownKey(const QString &id, Size size)
{
    return QString("crowns/%1/%2").arg(id, size == Size::Small ? "small" : "large");
}

// Keep storage keys and sync checks out of the widgets; callers handle visible rollback.
QPair<bool, bool> loadCrowns(const QString &id, bool hasSmallCrown)
{
    const auto settings = openSettings();
    return {hasSmallCrown && settings.value(crownKey(id, Size::Small), false).toBool(),
            settings.value(crownKey(id, Size::Large), false).toBool()};
}

bool saveCrowns(const QString &id, bool hasSmallCrown, QPair<bool, bool> crowns)
{
    auto settings = openSettings();
    if (hasSmallCrown)
        settings.setValue(crownKey(id, Size::Small), crowns.first);
    settings.setValue(crownKey(id, Size::Large), crowns.second);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

bool resetCrowns()
{
    auto settings = openSettings();
    // Leave the migration marker intact so a reset never reimports an old collection.
    settings.remove("crowns");
    settings.sync();
    return settings.status() == QSettings::NoError;
}

bool darkModeEnabled()
{
    return openSettings().value(darkModeKey, false).toBool();
}

bool saveDarkMode(bool enabled)
{
    auto settings = openSettings();
    settings.setValue(darkModeKey, enabled);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

bool needsMigration(const QSettings &settings)
{
    return !settings.value(migratedKey, false).toBool();
}

LegacyProgress readLegacyProgress(const QSettings &settings)
{
    LegacyProgress legacy;
    for (int i = 0; i < int(std::size(originalIds)); ++i) {
        for (const auto size : {Size::Small, Size::Large}) {
            const auto key = QString("monster_%1_%2").arg(i).arg(size == Size::Small ? "left" : "right");
            if (!settings.contains(key))
                continue;

            const auto value = settings.value(key);
            legacy.original.insert(key, value);
            if (value.toBool()) {
                const auto previous = originalIds[i];
                const auto updated = i < firstChangedIndex ? previous : updatedIds[i - firstChangedIndex];
                legacy.earned.append({i, size, previous, updated});
            }
        }
    }
    return legacy;
}

bool migrate(QSettings &settings, const LegacyProgress &legacy, const QStringList &assignments)
{
    if (!needsMigration(settings))
        return true;

    qsizetype nextAssignment = 0;
    QStringList keys;
    for (const auto &crown : legacy.earned) {
        auto id = crown.previousId;
        if (crown.previousId != crown.updatedId) {
            if (nextAssignment >= assignments.size())
                return false;
            id = assignments.at(nextAssignment++);
            if (!id.isEmpty() && id != crown.previousId && id != crown.updatedId)
                return false;
        }
        if (!id.isEmpty())
            keys.append(crownKey(id, crown.size));
    }
    if (nextAssignment != assignments.size())
        return false;

    // Back up even unassigned entries before importing, and mark completion only after the write succeeds.
    for (auto it = legacy.original.cbegin(); it != legacy.original.cend(); ++it)
        settings.setValue(backupPrefix + it.key(), it.value());
    settings.sync();
    if (settings.status() != QSettings::NoError)
        return false;

    for (const auto &key : keys)
        settings.setValue(key, true);
    settings.sync();
    if (settings.status() != QSettings::NoError)
        return false;

    settings.setValue(migratedKey, true);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

}

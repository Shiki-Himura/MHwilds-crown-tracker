#include "crownprogress.h"
#include "mainwindow.h"
#include "monstercard.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSet>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QToolButton>
#include <QUrl>
#include <QtTest>

namespace {

MonsterCard *tileNamed(const QWidget &grid, const QString &name)
{
    for (auto *tile : grid.findChildren<MonsterCard *>()) {
        if (tile->monsterName() == name)
            return tile;
    }
    return nullptr;
}

QString visibleText(const QLabel &label)
{
    QTextDocument document;
    document.setHtml(label.text());
    return document.toPlainText();
}

}

class CrownTrackerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, settingsDir.path());
        auto settings = CrownProgress::openSettings();
        QVERIFY(QDir::fromNativeSeparators(settings.fileName()).startsWith(settingsDir.path() + '/',
                                                                          Qt::CaseInsensitive));
    }

    void init()
    {
        auto settings = CrownProgress::openSettings();
        settings.remove("crowns");
        settings.remove("appearance");
        settings.sync();
        QCOMPARE(settings.status(), QSettings::NoError);
    }

    void showsCompleteRoster()
    {
        QTest::failOnWarning(QRegularExpression("^Missing monster icon:"));
        MainWindow window;
        window.show();
        const auto tiles = window.findChildren<MonsterCard *>();
        QCOMPARE(tiles.size(), 30);
        QVERIFY(!tileNamed(window, "Zoh Shia"));
        QVERIFY(tileNamed(window, "Xu-Wu"));
        QVERIFY(tileNamed(window, "Yian-Kut-Ku"));
        QVERIFY(tileNamed(window, "Guardian Doshaguma"));
        auto *scroll = window.findChild<QScrollArea *>("monsterScroll");
        QVERIFY(scroll);
        QTRY_COMPARE(tiles.at(0)->y(), tiles.at(1)->y());
        window.resize(440, 500);
        QTRY_VERIFY(tiles.at(0)->y() < tiles.at(1)->y());
        for (const auto *tile : tiles)
            QVERIFY(tile->x() + tile->width() <= scroll->viewport()->width());
        scroll->ensureWidgetVisible(tiles.last());
        QVERIFY(scroll->verticalScrollBar()->value() > 0);
    }

    void detailsDataCoversTheRoster()
    {
        QSet<QString> ids;
        QMap<QString, QStringList> locations;
        for (const auto &monster : CrownProgress::roster) {
            QVERIFY2(!monster.id.isEmpty() && !ids.contains(monster.id), qPrintable(monster.id));
            ids.insert(monster.id);
            QVERIFY2(!QPixmap(monster.iconPath()).isNull(), qPrintable(monster.id));
            QVERIFY2(!monster.bestElements.isEmpty(), qPrintable(monster.id));
            const auto names = monster.locationNames();
            QVERIFY2(!names.isEmpty(), qPrintable(monster.id));
            locations.insert(monster.id, names);
            QVERIFY2(monster.requiredHunterRank > 0 && !monster.huntName.isEmpty(), qPrintable(monster.id));
        }
        QCOMPARE(locations.value("alpha-doshaguma"), QStringList{"Windward Plains"});
        QCOMPARE(locations.value("lagiacrus"), (QStringList{"Scarlet Forest", "Wounded Hollow (HR 100+)"}));
        QCOMPARE(locations.value("seregios"), (QStringList{"Windward Plains", "Ruins of Wyveria"}));
    }

    void crownButtonsUpdateProgressAndPersist()
    {
        {
            MainWindow window;
            window.show();
            window.findChild<QLineEdit *>("monsterSearch")->setText("Guardian Doshaguma");
            auto *tile = tileNamed(window, "Guardian Doshaguma");
            QVERIFY(tile);
            auto *small = tile->findChild<QPushButton *>("smallCrown");
            auto *large = tile->findChild<QPushButton *>("largeCrown");
            const auto *smallStatus = tile->findChild<QLabel *>("smallCrownStatus");
            const auto *largeStatus = tile->findChild<QLabel *>("largeCrownStatus");
            auto *progress = window.findChild<QProgressBar *>("crownProgress");
            QVERIFY(small && large && smallStatus && largeStatus && progress);
            QVERIFY(!smallStatus->pixmap().isNull() && !largeStatus->pixmap().isNull());
            QVERIFY(smallStatus->pixmap().width() < largeStatus->pixmap().width());
            const auto neededSmall = smallStatus->pixmap().toImage();
            const auto neededLarge = largeStatus->pixmap().toImage();
            QVERIFY(small->text().contains("Small crown\nNeeded"));
            QVERIFY(large->text().contains("Large crown\nNeeded"));
            QCOMPARE(progress->maximum(), 59);
            QCOMPARE(progress->value(), 0);
            QTest::mouseClick(small, Qt::LeftButton);
            QCOMPARE(tile->crownStates(), qMakePair(true, false));
            QVERIFY(small->text().contains("Owned"));
            QVERIFY(large->text().contains("Needed"));
            QCOMPARE(smallStatus->accessibleName(), QString("Small crown: Owned"));
            QVERIFY(smallStatus->pixmap().toImage() != neededSmall);
            QCOMPARE(largeStatus->accessibleName(), QString("Large crown: Needed"));
            QCOMPARE(largeStatus->pixmap().toImage(), neededLarge);
            QCOMPARE(progress->value(), 1);
            large->setFocus();
            QTest::keyClick(large, Qt::Key_Space);
            QCOMPARE(tile->crownStates(), qMakePair(true, true));
            QCOMPARE(largeStatus->accessibleName(), QString("Large crown: Owned"));
            QVERIFY(largeStatus->pixmap().toImage() != neededLarge);
            QCOMPARE(progress->value(), 2);
        }

        MainWindow reopened;
        auto *tile = tileNamed(reopened, "Guardian Doshaguma");
        QVERIFY(tile);
        QCOMPARE(tile->crownStates(), qMakePair(true, true));
        QCOMPARE(tileNamed(reopened, "Doshaguma")->crownStates(), qMakePair(false, false));
        QCOMPARE(tileNamed(reopened, "Alpha-Doshaguma")->crownStates(), qMakePair(false, false));
    }

    void cardKeepsArtCrownsAndControlsInOrder()
    {
        MainWindow window;
        window.resize(440, 500);
        window.show();
        const auto *card = tileNamed(window, "Ajarakan");
        QVERIFY(card);
        const auto *art = card->findChild<QToolButton *>("monsterArt");
        const auto *smallStatus = card->findChild<QLabel *>("smallCrownStatus");
        const auto *largeStatus = card->findChild<QLabel *>("largeCrownStatus");
        const auto *small = card->findChild<QPushButton *>("smallCrown");
        const auto *large = card->findChild<QPushButton *>("largeCrown");
        QVERIFY(art && smallStatus && largeStatus && small && large);
        QVERIFY(art->width() > 70);
        QTRY_VERIFY(art->geometry().right() < smallStatus->geometry().left());
        QVERIFY(largeStatus->geometry().right() < small->geometry().left());
        QCOMPARE(small->x(), large->x());
        QVERIFY(small->geometry().bottom() < large->geometry().top());
        QVERIFY(small->height() < 52 && large->height() < 52);
        QVERIFY(card->rect().contains(large->geometry()));
    }

    void opensMonsterDetailsWithoutChangingCrowns()
    {
        MainWindow window;
        window.show();
        auto *card = tileNamed(window, "Ajarakan");
        QVERIFY(card);
        auto *art = card->findChild<QToolButton *>("monsterArt");
        QVERIFY(art && !art->icon().isNull());
        QTest::mouseClick(art, Qt::LeftButton);
        auto *details = window.findChild<QFrame *>("monsterDetails");
        auto *backdrop = window.findChild<QFrame *>("detailsBackdrop");
        QVERIFY(details && backdrop && details->isVisible());
        QVERIFY(!details->isWindow());
        QVERIFY(details->y() >= backdrop->height());
        QTRY_COMPARE(details->y() + details->height(), backdrop->height() - 10);
        auto *title = details->findChild<QLabel *>("dashboardTitle");
        auto *icon = details->findChild<QLabel *>("monsterDetailsIcon");
        QVERIFY(title && icon);
        QCOMPARE(title->text(), QString("Ajarakan"));
        QVERIFY(title->alignment().testFlag(Qt::AlignHCenter));
        QVERIFY(qAbs(icon->geometry().center().x() - title->geometry().center().x()) <= 1);
        QVERIFY(icon->geometry().bottom() < title->geometry().top());
        const auto ajarakanIcon = icon->pixmap();
        QVERIFY(!ajarakanIcon.isNull());
        QVERIFY(qMax(ajarakanIcon.deviceIndependentSize().width(), ajarakanIcon.deviceIndependentSize().height())
                > art->iconSize().width());
        QStringList labels;
        for (const auto *label : details->findChildren<QLabel *>())
            labels.append(label->text());
        QVERIFY(labels.contains("Oilwell Basin | Ruins of Wyveria"));
        auto *rank = details->findChild<QLabel *>("monsterHunterRank");
        QVERIFY(rank);
        QCOMPARE(visibleText(*rank), QString("HR 4+ for Ajarakan Ablaze"));
        QVERIFY(labels.contains("Flora / fauna requirements"));
        QVERIFY(!details->findChild<QLabel *>("monsterBestElements"));
        QVERIFY(icon->accessibleName().contains("Water"));
        QTest::mouseClick(details, Qt::LeftButton, {}, details->rect().center());
        QVERIFY(details->isVisible());
        QTest::mouseClick(backdrop, Qt::LeftButton, {}, QPoint(5, 5));
        QVERIFY(details->isVisible());
        QTRY_VERIFY(!backdrop->isVisible());
        QTest::keyClick(art, Qt::Key_Space);
        QTRY_COMPARE(details->y() + details->height(), backdrop->height() - 10);
        QVERIFY(details->findChildren<QPushButton *>().isEmpty());
        QCOMPARE(window.focusWidget(), details);
        QTest::keyClick(details, Qt::Key_Escape);
        QTRY_VERIFY(!backdrop->isVisible());
        auto *other = tileNamed(window, "Arkveld");
        QVERIFY(other);
        QTest::mouseClick(other->findChild<QToolButton *>("monsterArt"), Qt::LeftButton);
        QVERIFY(details->isVisible());
        QCOMPARE(title->text(), QString("Arkveld"));
        QCOMPARE(icon->accessibleName(), QString("Best elements: Dragon"));
        QCOMPARE(icon->findChildren<QLabel *>("elementWeaknessBadge").size(), 1);
        QVERIFY(!icon->pixmap().isNull());
        QVERIFY(icon->pixmap().toImage() != ajarakanIcon.toImage());
        QCOMPARE(details->findChild<QLabel *>("monsterLocations")->text(),
                 QString("Windward Plains | Scarlet Forest | Oilwell Basin | Iceshard Cliffs | Ruins of Wyveria"));
        QCOMPARE(visibleText(*rank), QString("HR 40+ for Awaking From a Dream"));
        QCOMPARE(window.findChildren<QFrame *>("monsterDetails").size(), 1);
        QCOMPARE(card->crownStates(), qMakePair(false, false));

        QTest::keyClick(details, Qt::Key_Escape);
        QTRY_VERIFY(!backdrop->isVisible());
        window.resize(window.minimumSize());
        auto *lagiacrus = tileNamed(window, "Lagiacrus");
        QVERIFY(lagiacrus);
        lagiacrus->findChild<QToolButton *>("monsterArt")->click();
        QTRY_COMPARE(details->y() + details->height(), backdrop->height() - 10);
        QVERIFY2(details->y() >= 0, qPrintable(QString("Sheet height %1 in backdrop height %2")
                                                   .arg(details->height()).arg(backdrop->height())));
        QCOMPARE(details->findChild<QLabel *>("monsterLocations")->text(),
                 QString("Scarlet Forest | Wounded Hollow (HR 100+)"));
        QCOMPARE(visibleText(*rank), QString("HR 31+ for The Sea-Born Lord\n"
                                             "First complete A World Turned Upside Down and Forest Doshaguma."));
    }

    void overlaysTiedElementsOnMonsterArtwork()
    {
        MainWindow window;
        window.show();
        auto *card = tileNamed(window, "Mizutsune");
        QVERIFY(card);
        auto *art = card->findChild<QToolButton *>("monsterArt");
        QVERIFY(art);
        art->click();
        auto *icon = window.findChild<QLabel *>("monsterDetailsIcon");
        QVERIFY(icon);
        const auto badges = icon->findChildren<QLabel *>("elementWeaknessBadge", Qt::FindDirectChildrenOnly);
        QCOMPARE(badges.size(), 2);
        QCOMPARE(badges[0]->accessibleName(), QString("Thunder"));
        QCOMPARE(badges[1]->accessibleName(), QString("Dragon"));
        QCOMPARE(badges[0]->geometry().bottomRight(), icon->rect().bottomRight());
        QCOMPARE(badges[1]->geometry().bottom(), icon->rect().bottom());
        QVERIFY(badges[1]->geometry().right() < badges[0]->geometry().left());
        for (const auto *badge : badges) {
            QVERIFY(badge->isVisible());
            QVERIFY(!badge->pixmap().isNull());
            QCOMPARE(badge->toolTip(), badge->accessibleName());
        }
        for (const auto *key : {"fire", "water", "thunder", "ice", "dragon"}) {
            const auto path = QString(":/icons/element-icons/%1.svg").arg(key);
            QVERIFY2(!QPixmap(path).isNull(), qPrintable(path));
        }
    }

    void opensQuestLinkInBrowser()
    {
        openedQuestUrl.clear();
        QDesktopServices::setUrlHandler("https", this, "captureQuestUrl");
        const auto resetHandler = qScopeGuard([] { QDesktopServices::unsetUrlHandler("https"); });
        MainWindow window;
        window.show();
        auto *card = tileNamed(window, "Guardian Doshaguma");
        QVERIFY(card);
        auto *art = card->findChild<QToolButton *>("monsterArt");
        QVERIFY(art);
        QTest::mouseClick(art, Qt::LeftButton);
        auto *details = window.findChild<QFrame *>("monsterDetails");
        auto *rank = window.findChild<QLabel *>("monsterHunterRank");
        QVERIFY(details && rank);
        QTRY_COMPARE(details->geometry().bottom(), details->parentWidget()->height() - 11);
        QCOMPARE(window.focusWidget(), details);
        QTest::keyClick(details, Qt::Key_Tab);
        QCOMPARE(window.focusWidget(), rank);
        QTest::keyClick(rank, Qt::Key_Return);
        const QUrl expected("https://monsterhunterwilds.wiki.fextralife.com/Pallid_Beast%27s_Lament");
        QCOMPARE(openedQuestUrl, expected);

        openedQuestUrl.clear();
        const int linkX = rank->contentsRect().left()
                          + rank->fontMetrics().horizontalAdvance("HR 5+ for ") + 12;
        QTest::mouseClick(rank, Qt::LeftButton, {}, QPoint(linkX, rank->rect().center().y()));
        QCOMPARE(openedQuestUrl, expected);
    }

    void remembersDarkMode()
    {
        QTest::failOnWarning(QRegularExpression("Could not parse stylesheet"));
        QString lightStyle;
        QString darkStyle;
        {
            MainWindow window;
            window.show();
            auto *toggle = window.findChild<QPushButton *>("darkModeToggle");
            QVERIFY(toggle);
            QVERIFY(!toggle->isChecked());
            lightStyle = window.styleSheet();
            QTest::mouseClick(toggle, Qt::LeftButton);
            QVERIFY(toggle->isChecked());
            darkStyle = window.styleSheet();
            QVERIFY(darkStyle != lightStyle);
        }

        {
            MainWindow reopened;
            reopened.show();
            auto *toggle = reopened.findChild<QPushButton *>("darkModeToggle");
            QVERIFY(toggle && toggle->isChecked());
            QCOMPARE(reopened.styleSheet(), darkStyle);
            QTest::mouseClick(toggle, Qt::LeftButton);
            QVERIFY(!toggle->isChecked());
            QCOMPARE(reopened.styleSheet(), lightStyle);
        }
        MainWindow reopened;
        QVERIFY(!reopened.findChild<QPushButton *>("darkModeToggle")->isChecked());
    }

    void alphaDoshagumaOnlyTracksLargeCrown()
    {
        using namespace CrownProgress;
        auto settings = openSettings();
        settings.setValue(crownKey("alpha-doshaguma", Size::Small), true);
        settings.sync();

        MainWindow window;
        window.show();
        auto *alpha = tileNamed(window, "Alpha-Doshaguma");
        auto *regular = tileNamed(window, "Doshaguma");
        auto *progress = window.findChild<QProgressBar *>("crownProgress");
        auto *needed = window.findChild<QPushButton *>("filterNeeded");
        auto *complete = window.findChild<QPushButton *>("filterComplete");
        QVERIFY(alpha && regular && progress && needed && complete);
        QVERIFY(!alpha->findChild<QPushButton *>("smallCrown"));
        QVERIFY(!alpha->findChild<QLabel *>("smallCrownStatus"));
        QVERIFY(regular->findChild<QPushButton *>("smallCrown"));
        QCOMPARE(progress->value(), 0);

        needed->click();
        QVERIFY(alpha->isVisible());
        auto *large = alpha->findChild<QPushButton *>("largeCrown");
        QVERIFY(large);
        large->click();
        QCOMPARE(progress->value(), 1);
        QVERIFY(!alpha->isVisible());
        complete->click();
        QVERIFY(alpha->isVisible());
        QVERIFY(!regular->isVisible());
        QCOMPARE(openSettings().value(crownKey("alpha-doshaguma", Size::Large)).toBool(), true);
    }

    void searchAndFiltersUpdateWhenACrownChanges()
    {
        MainWindow window;
        window.show();
        auto *search = window.findChild<QLineEdit *>("monsterSearch");
        auto *needed = window.findChild<QPushButton *>("filterNeeded");
        auto *complete = window.findChild<QPushButton *>("filterComplete");
        auto *empty = window.findChild<QLabel *>("emptyResults");
        auto *tile = tileNamed(window, "Rey-Dau");
        QVERIFY(search && needed && complete && empty && tile);

        QTest::mouseClick(needed, Qt::LeftButton);
        search->setText("rey dau");
        QVERIFY(tile->isVisible());
        QVERIFY(!tileNamed(window, "Seregios")->isVisible());
        QTest::mouseClick(tile->findChild<QPushButton *>("smallCrown"), Qt::LeftButton);
        QVERIFY(tile->isVisible());
        QTest::mouseClick(tile->findChild<QPushButton *>("largeCrown"), Qt::LeftButton);
        QVERIFY(!tile->isVisible());
        QVERIFY(empty->isVisible());
        QTest::mouseClick(complete, Qt::LeftButton);
        QVERIFY(tile->isVisible());
        QVERIFY(!empty->isVisible());
        QTest::mouseClick(tile->findChild<QPushButton *>("largeCrown"), Qt::LeftButton);
        QVERIFY(!tile->isVisible());
        QVERIFY(empty->isVisible());
    }

    void reviewsLegacyCrownsAndDoesNotReimportAfterReset()
    {
        using namespace CrownProgress;

        auto settings = openSettings();
        settings.remove("crowns");
        settings.setValue("monster_0_left", true);
        settings.setValue("monster_0_right", false);
        settings.setValue("monster_15_left", true);
        settings.setValue("monster_15_right", true);
        settings.setValue("monster_25_left", true);
        settings.sync();

        bool reviewed = false;
        QTimer::singleShot(0, this, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog)
                return;
            const auto choices = dialog->findChildren<QComboBox *>();
            if (choices.size() != 3) {
                dialog->reject();
                return;
            }
            const auto oldChoice = choices.at(0)->findData("lala-barina");
            const auto newChoice = choices.at(1)->findData("lagiacrus");
            reviewed = oldChoice > 0 && newChoice > 0;
            choices.at(0)->setCurrentIndex(oldChoice);
            choices.at(1)->setCurrentIndex(newChoice);
            dialog->accept();
        });
        QVERIFY(MainWindow::migrateLegacyProgress());
        QVERIFY(reviewed);
        QVERIFY(!needsMigration(settings));
        QCOMPARE(settings.value("legacyCrownBackup/monster_0_right"), QVariant(false));
        QCOMPARE(settings.value("legacyCrownBackup/monster_25_left"), QVariant(true));

        {
            MainWindow window;
            QCOMPARE(tileNamed(window, "Ajarakan")->crownStates(), qMakePair(true, false));
            QCOMPARE(tileNamed(window, "Lala-Barina")->crownStates(), qMakePair(true, false));
            QCOMPARE(tileNamed(window, "Lagiacrus")->crownStates(), qMakePair(false, true));
            QCOMPARE(tileNamed(window, "Xu-Wu")->crownStates(), qMakePair(false, false));
            QCOMPARE(tileNamed(window, "Seregios")->crownStates(), qMakePair(false, false));
            auto *reset = window.findChild<QAction *>("actionReset_Crowns");
            QVERIFY(reset);
            reset->trigger();
            QCOMPARE(tileNamed(window, "Lagiacrus")->crownStates(), qMakePair(false, false));
        }

        QVERIFY(MainWindow::migrateLegacyProgress());
        MainWindow reopened;
        for (const auto *tile : reopened.findChildren<MonsterCard *>())
            QCOMPARE(tile->crownStates(), qMakePair(false, false));
        QCOMPARE(settings.value("legacyCrownBackup/monster_15_left"), QVariant(true));
    }

private:
    Q_INVOKABLE void captureQuestUrl(const QUrl &url) { openedQuestUrl = url; }

    QUrl openedQuestUrl;
    QTemporaryDir settingsDir;
};

QTEST_MAIN(CrownTrackerTest)
#include "crowntracker_test.moc"

#include "crownprogress.h"
#include "dashboardtheme.h"
#include "mainwindow.h"
#include "monstercard.h"
#include "monsterdetailssheet.h"
#include "ui_mainwindow.h"
#ifdef Q_OS_WIN
#include "weaknessinstaller.h"
#endif

#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString monsterName(const QString &id)
{
    for (const auto &monster : CrownProgress::roster) {
        if (monster.id == id)
            return monster.name;
    }
    return id;
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
#ifdef Q_OS_WIN
    connect(ui->actionWeaknessIndicator, &QAction::triggered, this, [this] {
        WeaknessInstaller(this).exec();
    });
#else
    ui->menuMods->menuAction()->setVisible(false);
#endif
    setWindowTitle(tr("Monster Hunter Wilds Crown Tracker"));
    setMinimumSize(440, 420);

    auto *layout = new QVBoxLayout(ui->centralwidget);
    layout->setContentsMargins(20, 15, 20, 15);
    layout->setSpacing(12);

    // Keep the theme control and collection summary outside the scrolling roster.
    auto *header = new QVBoxLayout;
    header->setSpacing(3);
    auto *title = new QLabel(tr("Crown Tracker"));
    title->setObjectName("dashboardTitle");
    auto *hint = new QLabel(tr("Select a crown to mark it as owned or needed."));
    hint->setObjectName("dashboardHint");
    hint->setWordWrap(true);
    header->addWidget(title);
    header->addWidget(hint);
    auto *headerRow = new QHBoxLayout;
    headerRow->setSpacing(12);
    headerRow->addLayout(header, 1);
    auto *theme = new QPushButton;
    theme->setObjectName("darkModeToggle");
    theme->setProperty("toolbarButton", true);
    theme->setCheckable(true);
    theme->setCursor(Qt::PointingHandCursor);
    theme->setMinimumSize(123, 34);
    headerRow->addWidget(theme, 0, Qt::AlignTop);
    layout->addLayout(headerRow);

    auto *panel = new QFrame;
    panel->setObjectName("progressPanel");
    auto *summary = new QVBoxLayout(panel);
    summary->setContentsMargins(14, 10, 14, 12);
    summary->setSpacing(8);
    auto *counts = new QHBoxLayout;
    m_owned = new QLabel;
    m_owned->setObjectName("ownedCount");
    m_needed = new QLabel;
    m_needed->setObjectName("neededCount");
    counts->addWidget(m_owned);
    counts->addStretch();
    counts->addWidget(m_needed);
    summary->addLayout(counts);
    m_progress = new QProgressBar;
    m_progress->setObjectName("crownProgress");
    m_progress->setAccessibleName(tr("Overall crown progress"));
    m_progress->setTextVisible(false);
    summary->addWidget(m_progress);
    layout->addWidget(panel);

    // Search and crown status narrow the same roster without changing saved progress.
    auto *controls = new QHBoxLayout;
    controls->setSpacing(6);
    m_search = new QLineEdit;
    m_search->setObjectName("monsterSearch");
    m_search->setPlaceholderText(tr("Find a monster..."));
    m_search->setAccessibleName(tr("Find a monster"));
    m_search->setMinimumWidth(100);
    controls->addWidget(m_search, 1);
    m_filters = new QButtonGroup(this);
    const auto addFilter = [this, controls](Filter filter, const QString &name, const QString &text) {
        auto *button = new QPushButton(text);
        button->setObjectName(name);
        button->setProperty("toolbarButton", true);
        button->setCheckable(true);
        button->setChecked(filter == Filter::All);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(36);
        m_filters->addButton(button, int(filter));
        controls->addWidget(button);
    };
    addFilter(Filter::All, "filterAll", tr("All"));
    addFilter(Filter::Needed, "filterNeeded", tr("Still needed"));
    addFilter(Filter::Complete, "filterComplete", tr("Complete"));
    layout->addLayout(controls);

    // Reserve scrollbar space so filtering does not shift the responsive column count.
    m_scroll = new QScrollArea;
    m_scroll->setObjectName("monsterScroll");
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    auto *gridHost = new QWidget;
    gridHost->setObjectName("monsterGrid");
    m_grid = new QGridLayout(gridHost);
    m_grid->setContentsMargins(0, 0, 10, 0);
    m_grid->setSpacing(12);
    m_grid->setAlignment(Qt::AlignTop);
    m_empty = new QLabel(tr("No monsters match this view."), gridHost);
    m_empty->setObjectName("emptyResults");
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setMinimumHeight(90);

    m_details = new MonsterDetailsSheet(this);
    // Keep one card per roster entry; filtering only changes visibility and placement.
    for (const auto &monster : CrownProgress::roster) {
        auto *card = new MonsterCard(monster, gridHost);
        m_cards.append(card);
        connect(card, &MonsterCard::detailsRequested, this, [this, card, &monster] {
            m_details->showMonster(card->monsterName(), monster);
        });
        connect(card, &MonsterCard::crownStateChanged, this, [this] {
            updateProgress();
            if (m_filters->checkedId() != int(Filter::All))
                layoutMonsterCards();
        });
    }

    m_scroll->setWidget(gridHost);
    layout->addWidget(m_scroll, 1);
    const auto filterChanged = [this] {
        layoutMonsterCards();
        m_scroll->verticalScrollBar()->setValue(0);
    };
    connect(m_filters, &QButtonGroup::idClicked, this, filterChanged);
    connect(m_search, &QLineEdit::textChanged, this, filterChanged);
    const auto applyTheme = [this, theme](bool dark) {
        theme->setChecked(dark);
        theme->setText(dark ? tr("Dark mode: On") : tr("Dark mode: Off"));
        setStyleSheet(DashboardTheme::styleSheet(dark));
        m_details->setLinkColor(DashboardTheme::accentColor(dark));
    };
    applyTheme(CrownProgress::darkModeEnabled());
    connect(theme, &QPushButton::clicked, this, [this, theme, applyTheme](bool dark) {
        if (!CrownProgress::saveDarkMode(dark)) {
            theme->setChecked(!dark);
            QMessageBox::warning(this, tr("Crown Tracker"), tr("Could not save the appearance preference."));
            return;
        }
        applyTheme(dark);
    });
    m_search->setFocus();
    m_scroll->viewport()->installEventFilter(this);
    resize(1060, 750);
    updateProgress();
    layoutMonsterCards();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (m_scroll && watched == m_scroll->viewport() && event->type() == QEvent::Resize
        && m_columns != gridColumns())
        layoutMonsterCards();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_details)
        m_details->setGeometry(rect());
}

bool MainWindow::focusNextPrevChild(bool next)
{
    return (m_details && m_details->trapFocus(next)) || QMainWindow::focusNextPrevChild(next);
}

int MainWindow::gridColumns() const
{
    const auto margins = m_grid->contentsMargins();
    const int width = m_scroll->viewport()->width() - margins.left() - margins.right();
    const int gap = m_grid->horizontalSpacing();
    return qMax(1, (width + gap) / (MonsterCard::MinimumWidth + gap));
}

void MainWindow::updateProgress()
{
    int owned = 0;
    int total = 0;
    for (const auto *card : m_cards) {
        const auto [small, large] = card->crownStates();
        owned += int(small) + int(large);
        total += card->crownCount();
    }
    m_owned->setText(tr("%1 of %2 crowns owned").arg(owned).arg(total));
    m_needed->setText(tr("%1 still needed").arg(total - owned));
    m_progress->setRange(0, total);
    m_progress->setValue(owned);
}

void MainWindow::layoutMonsterCards()
{
    const int columns = gridColumns();
    if (columns != m_columns) {
        // Clear old column constraints so they don't keep the grid wide after it shrinks.
        for (int i = 0; i < qMax(columns, m_columns); ++i) {
            m_grid->setColumnMinimumWidth(i, i < columns ? MonsterCard::MinimumWidth : 0);
            m_grid->setColumnStretch(i, i < columns ? 1 : 0);
        }
        m_columns = columns;
    }
    while (auto *item = m_grid->takeAt(0))
        delete item;

    auto query = m_search->text().trimmed();
    query.replace('-', ' ');
    const auto filter = Filter(m_filters->checkedId());
    int visible = 0;
    for (auto *card : m_cards) {
        auto name = card->monsterName();
        name.replace('-', ' ');
        const auto [small, large] = card->crownStates();
        const bool complete = int(small) + int(large) == card->crownCount();
        const bool show = name.contains(query, Qt::CaseInsensitive)
            && (filter == Filter::All || (filter == Filter::Complete) == complete);
        card->setVisible(show);
        if (show) {
            m_grid->addWidget(card, visible / m_columns, visible % m_columns);
            ++visible;
        }
    }
    m_empty->setVisible(visible == 0);
    if (visible == 0)
        m_grid->addWidget(m_empty, 0, 0, 1, m_columns);
}

bool MainWindow::migrateLegacyProgress()
{
    using namespace CrownProgress;

    auto settings = openSettings();
    if (!needsMigration(settings))
        return true;

    const auto legacy = readLegacyProgress(settings);
    QStringList assignments;
    if (std::any_of(legacy.earned.cbegin(), legacy.earned.cend(),
                    [](const LegacyCrown &crown) { return crown.previousId != crown.updatedId; })) {
        // Only ask about slots whose meaning changed between the two historical rosters.
        QDialog dialog;
        dialog.setWindowTitle(tr("Import Saved Crowns"));
        dialog.resize(570, 380);
        auto *layout = new QVBoxLayout(&dialog);
        auto *intro = new QLabel(tr(
            "An older version saved some crowns by position, and those positions changed. "
            "Choose which monster earned each crown, or leave it unassigned. "
            "The original settings will be backed up. Cancel closes the tracker without importing."));
        intro->setWordWrap(true);
        layout->addWidget(intro);

        auto *scroll = new QScrollArea;
        auto *rows = new QWidget;
        auto *form = new QFormLayout(rows);
        QList<QComboBox *> choices;
        for (const auto &crown : legacy.earned) {
            if (crown.previousId == crown.updatedId)
                continue;
            auto *choice = new QComboBox;
            choice->addItem(tr("Leave unassigned"), QString());
            choice->addItem(monsterName(crown.previousId), crown.previousId);
            choice->addItem(monsterName(crown.updatedId), crown.updatedId);
            const auto label = crown.size == Size::Small ? tr("Slot %1, small crown") : tr("Slot %1, large crown");
            form->addRow(label.arg(crown.index + 1), choice);
            choices.append(choice);
        }
        scroll->setWidget(rows);
        scroll->setWidgetResizable(true);
        layout->addWidget(scroll);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addWidget(buttons);
        if (dialog.exec() != QDialog::Accepted)
            return false;

        for (const auto *choice : choices)
            assignments.append(choice->currentData().toString());
    }

    if (migrate(settings, legacy, assignments))
        return true;

    QMessageBox::warning(nullptr, tr("Crown Tracker"), tr("Could not import saved crown progress."));
    return false;
}

void MainWindow::on_actionQuit_triggered()
{
    QApplication::quit();
}

void MainWindow::on_actionReset_Crowns_triggered()
{
    if (!CrownProgress::resetCrowns()) {
        QMessageBox::warning(this, tr("Crown Tracker"), tr("Could not reset crown progress."));
        return;
    }
    for (auto *card : m_cards)
        card->setCrownState(false, false);
    updateProgress();
    layoutMonsterCards();
}

void MainWindow::on_actionAbout_triggered()
{
    QMessageBox::about(this, tr("About Monster Hunter Crown Tracker"),
        tr("Version %1\n"
           "Created by Shiki\n\n"
           "Track small and large crowns in Monster Hunter Wilds. Mark crowns as owned, "
           "see your collection progress, and search or filter monsters to find the crowns "
           "you still need.\n\n"
           "Select a monster icon to see known locations, the Hunter Rank for a named hunt, "
           "and a link to its community wiki quest page.\n\n"
           "Crown progress and your light or dark theme preference are saved locally.\n\n"
           "Feedback on Discord: shiki_himura").arg(QStringLiteral("0.3.6")));
}

MainWindow::~MainWindow()
{
    delete ui;
}

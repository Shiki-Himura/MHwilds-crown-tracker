#include "monstercard.h"
#include "crownprogress.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

    void configureCrownButton(QPushButton *button, const QString &name, const QString &icon)
    {
        button->setObjectName(name);
        button->setProperty("crownButton", true);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setIcon(QIcon(icon));
        button->setIconSize(QSize(18, 18));
        button->setMinimumHeight(38);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
}

MonsterCard::MonsterCard(const CrownProgress::Monster &monster, QWidget *parent)
    : QFrame(parent)
    , m_id(monster.id)
    , m_name(new QLabel(monster.name, this))
    , m_smallStatus(monster.hasSmallCrown ? new QLabel(this) : nullptr)
    , m_largeStatus(new QLabel(this))
    , m_small(monster.hasSmallCrown ? new QPushButton(this) : nullptr)
    , m_large(new QPushButton(this))
{
    using namespace CrownProgress;

    setMinimumWidth(MinimumWidth);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAccessibleName(monster.name);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(12);

    // Opening details is a separate action from changing either crown.
    auto *art = new QToolButton(this);
    art->setObjectName("monsterArt");
    art->setFixedSize(88, 88);
    art->setCursor(Qt::PointingHandCursor);
    art->setFocusPolicy(Qt::StrongFocus);
    art->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    art->setText(tr("Details"));
    art->setToolTip(tr("View details for %1").arg(monster.name));
    art->setAccessibleName(art->toolTip());
    const auto iconPath = monster.iconPath();
    const QPixmap icon(iconPath);
    if (icon.isNull())
        qWarning("Missing monster icon: %s", qPrintable(iconPath));
    else
        art->setIcon(QIcon(icon));
    art->setIconSize(QSize(60, 60));
    connect(art, &QToolButton::clicked, this, &MonsterCard::detailsRequested);
    layout->addWidget(art, 0, Qt::AlignVCenter);

    auto *labels = new QVBoxLayout;
    labels->setSpacing(4);
    labels->setAlignment(Qt::AlignVCenter);
    m_name->setObjectName("monsterName");
    m_name->setWordWrap(true);
    labels->addWidget(m_name);
    if (m_smallStatus)
        m_smallStatus->setObjectName("smallCrownStatus");
    m_largeStatus->setObjectName("largeCrownStatus");
    auto *indicators = new QHBoxLayout;
    indicators->setSpacing(5);
    for (auto *badge : {m_smallStatus, m_largeStatus}) {
        if (!badge)
            continue;
        badge->setProperty("crownIndicator", true);
        badge->setAlignment(Qt::AlignCenter);
        badge->setFixedSize(29, 26);
        indicators->addWidget(badge);
    }
    indicators->addStretch();
    labels->addLayout(indicators);
    layout->addLayout(labels, 1);

    configureCrownButton(m_large, "largeCrown", ":/icons/MHWilds_Icons/big_crown.png");
    // Monsters without a small crown have no button or badge for it, even in old saves.
    auto *buttons = new QVBoxLayout;
    buttons->setAlignment(Qt::AlignVCenter);
    buttons->setSpacing(6);
    if (m_small) {
        configureCrownButton(m_small, "smallCrown", ":/icons/MHWilds_Icons/small_crown.png");
        buttons->addWidget(m_small);
        connect(m_small, &QPushButton::clicked, this, &MonsterCard::saveCrownState);
    }
    buttons->addWidget(m_large);
    layout->addLayout(buttons);

    const auto [small, large] = loadCrowns(m_id, m_small != nullptr);
    setCrownState(small, large);
    connect(m_large, &QPushButton::clicked, this, &MonsterCard::saveCrownState);
}

QString MonsterCard::monsterName() const
{
    return m_name->text();
}

int MonsterCard::crownCount() const
{
    return m_small ? 2 : 1;
}

QPair<bool, bool> MonsterCard::crownStates() const
{
    return {m_small && m_small->isChecked(), m_large->isChecked()};
}

void MonsterCard::setCrownState(bool small, bool large)
{
    if (m_small)
        m_small->setChecked(small);
    m_large->setChecked(large);
    refreshStatus();
}

void MonsterCard::saveCrownState()
{
    using namespace CrownProgress;

    const bool hasSmallCrown = m_small != nullptr;
    const auto [oldSmall, oldLarge] = loadCrowns(m_id, hasSmallCrown);
    // Qt toggles the button before emitting clicked; restore the stored state if the write fails.
    if (!saveCrowns(m_id, hasSmallCrown, crownStates())) {
        setCrownState(oldSmall, oldLarge);
        QMessageBox::warning(this, tr("Crown Tracker"), tr("Could not save crown progress."));
        return;
    }

    refreshStatus();
    emit crownStateChanged();
}

void MonsterCard::refreshStatus()
{
    auto updateCrown = [this](QPushButton *button, QLabel *badge, const QString &size, int pixels) {
        const bool owned = button->isChecked();
        const auto status = owned ? tr("Owned") : tr("Needed");
        const auto action = owned ? tr("Mark as needed") : tr("Mark as owned");
        button->setText(tr("%1\n%2").arg(size, status));
        button->setAccessibleName(tr("%1, %2: %3").arg(monsterName(), size, status));
        button->setAccessibleDescription(action);
        button->setToolTip(action);

        badge->setPixmap(button->icon().pixmap(QSize(pixels, pixels), badge->devicePixelRatioF(),
                                               owned ? QIcon::Normal : QIcon::Disabled));
        const auto description = tr("%1: %2").arg(size, status);
        badge->setAccessibleName(description);
        badge->setToolTip(description);
        if (badge->property("owned") != QVariant(owned)) {
            badge->setProperty("owned", owned);
            // Qt doesn't automatically reapply stylesheet selectors when a dynamic property changes.
            badge->style()->unpolish(badge);
            badge->style()->polish(badge);
            badge->update();
        }
    };
    if (m_small)
        updateCrown(m_small, m_smallStatus, tr("Small crown"), 17);
    updateCrown(m_large, m_largeStatus, tr("Large crown"), 22);
}

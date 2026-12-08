#include "monsterdetailssheet.h"
#include "crownprogress.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPixmap>
#include <QShortcut>
#include <QVariantAnimation>
#include <QVBoxLayout>

namespace {
struct ElementBadge {
    const char *key;
    const char *name;
};

ElementBadge elementBadge(CrownProgress::Element element)
{
    using CrownProgress::Element;
    switch (element) {
    case Element::Fire: return {"fire", QT_TRANSLATE_NOOP("ElementNames", "Fire")};
    case Element::Water: return {"water", QT_TRANSLATE_NOOP("ElementNames", "Water")};
    case Element::Thunder: return {"thunder", QT_TRANSLATE_NOOP("ElementNames", "Thunder")};
    case Element::Ice: return {"ice", QT_TRANSLATE_NOOP("ElementNames", "Ice")};
    case Element::Dragon: return {"dragon", QT_TRANSLATE_NOOP("ElementNames", "Dragon")};
    }
    Q_UNREACHABLE();
}

QUrl questWikiUrl(QString questName)
{
    return QUrl::fromEncoded("https://monsterhunterwilds.wiki.fextralife.com/"
                             + QUrl::toPercentEncoding(questName.replace(' ', '_')));
}
}

MonsterDetailsSheet::MonsterDetailsSheet(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("detailsBackdrop");
    hide();

    m_detailsSheet = new QFrame(this);
    m_detailsSheet->setObjectName("monsterDetails");
    m_detailsSheet->setFocusPolicy(Qt::StrongFocus);
    auto *layout = new QVBoxLayout(m_detailsSheet);
    layout->setContentsMargins(18, 10, 18, 12);
    layout->setSpacing(6);
    m_detailsIcon = new QLabel;
    m_detailsIcon->setObjectName("monsterDetailsIcon");
    m_detailsIcon->setFixedSize(80, 80);
    m_detailsIcon->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_detailsIcon, 0, Qt::AlignHCenter);
    m_detailsTitle = new QLabel;
    m_detailsTitle->setObjectName("dashboardTitle");
    m_detailsTitle->setAlignment(Qt::AlignCenter);
    m_detailsTitle->setWordWrap(true);
    layout->addWidget(m_detailsTitle);

    // Detail sections share wrapping and theme rules so new fields fit narrow windows.
    const auto addSection = [layout](const QString &text) {
        auto *section = new QLabel(text);
        section->setProperty("detailsSection", true);
        section->setWordWrap(true);
        layout->addWidget(section);
        return section;
    };
    m_detailsLocation = addSection(QString());
    m_detailsLocation->setObjectName("monsterLocations");
    m_detailsHunterRank = addSection(QString());
    m_detailsHunterRank->setObjectName("monsterHunterRank");
    m_detailsHunterRank->setTextFormat(Qt::RichText);
    m_detailsHunterRank->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
    m_detailsHunterRank->setFocusPolicy(Qt::TabFocus);
    const auto openQuest = [this] {
        if (!QDesktopServices::openUrl(m_detailsQuestUrl))
            QMessageBox::warning(this, tr("Crown Tracker"), tr("Could not open the quest page in your browser."));
    };
    connect(m_detailsHunterRank, &QLabel::linkActivated, this, openQuest);
    new QShortcut(QKeySequence(Qt::Key_Return), m_detailsHunterRank, this, openQuest, Qt::WidgetShortcut);
    new QShortcut(QKeySequence(Qt::Key_Enter), m_detailsHunterRank, this, openQuest, Qt::WidgetShortcut);
    addSection(tr("Flora / fauna requirements"));

    new QShortcut(QKeySequence(Qt::Key_Escape), this, this, &MonsterDetailsSheet::closeDetails,
                  Qt::WidgetWithChildrenShortcut);
    // Retain the overlay until closing finishes so the covered controls cannot take focus early.
    m_detailsAnimation = new QVariantAnimation(this);
    m_detailsAnimation->setStartValue(0.0);
    m_detailsAnimation->setEndValue(1.0);
    m_detailsAnimation->setDuration(200);
    m_detailsAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_detailsAnimation, &QVariantAnimation::valueChanged, this, &MonsterDetailsSheet::positionDetailsSheet);
    connect(m_detailsAnimation, &QVariantAnimation::finished, this, [this] {
        if (m_detailsAnimation->direction() == QAbstractAnimation::Backward) {
            hide();
            if (m_detailsPreviousFocus && m_detailsPreviousFocus->isVisible())
                m_detailsPreviousFocus->setFocus();
            m_detailsPreviousFocus.clear();
        }
    });
}

void MonsterDetailsSheet::showMonster(const QString &name, const CrownProgress::Monster &monster)
{
    if (!isVisible())
        m_detailsPreviousFocus = window()->focusWidget();
    const QPixmap icon(monster.iconPath());
    if (icon.isNull()) {
        m_detailsIcon->clear();
    } else {
        const auto scale = m_detailsIcon->devicePixelRatioF();
        auto pixmap = icon.scaled(m_detailsIcon->size() * scale, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        pixmap.setDevicePixelRatio(scale);
        m_detailsIcon->setPixmap(pixmap);
    }
    updateElementBadges(monster);
    m_detailsTitle->setText(name);
    const auto locations = monster.locationNames();
    m_detailsLocation->setText(locations.join(tr(" | ")));
    m_detailsQuestUrl = questWikiUrl(monster.huntName);
    const auto url = m_detailsQuestUrl.toString(QUrl::FullyEncoded);
    const auto color = m_detailsHunterRank->palette().color(QPalette::Link).name();
    const auto link = QStringLiteral("<a href=\"%1\" style=\"color:%2\">%3</a>")
                          .arg(url.toHtmlEscaped(), color, monster.huntName.toHtmlEscaped());
    QString hunt = tr("HR %1+ for %2").toHtmlEscaped()
                       .arg(monster.requiredHunterRank).arg(link);
    if (monster.huntPrerequisite)
        hunt += QStringLiteral("<br>") + QCoreApplication::translate("MainWindow", monster.huntPrerequisite).toHtmlEscaped();
    m_detailsHunterRank->setText(hunt);
    m_detailsSheet->setAccessibleName(tr("Details for %1").arg(name));
    setGeometry(parentWidget()->rect());
    positionDetailsSheet();
    raise();
    show();
    m_detailsSheet->setFocus();
    m_detailsAnimation->setDirection(QAbstractAnimation::Forward);
    m_detailsAnimation->start();
}

void MonsterDetailsSheet::updateElementBadges(const CrownProgress::Monster &monster)
{
    // Anchor badges to the artwork, not the sheet, so they overlap its bottom-right corner.
    for (auto *badge : m_detailsIcon->findChildren<QLabel *>("elementWeaknessBadge", Qt::FindDirectChildrenOnly))
        delete badge;

    constexpr int badgeSize = 24;
    constexpr int pitch = badgeSize + 2;
    const int columns = qMax(1, m_detailsIcon->width() / pitch);
    QStringList elementNames;
    for (const auto element : monster.bestElements) {
        const auto [key, sourceName] = elementBadge(element);
        const auto elementName = QCoreApplication::translate("ElementNames", sourceName);
        const int index = int(elementNames.size());
        elementNames.append(elementName);
        auto *badge = new QLabel(m_detailsIcon);
        badge->setObjectName("elementWeaknessBadge");
        badge->setAlignment(Qt::AlignCenter);
        badge->setFixedSize(badgeSize, badgeSize);
        badge->setPixmap(QIcon(QStringLiteral(":/icons/element-icons/%1.svg").arg(QLatin1String(key)))
                             .pixmap(QSize(19, 19), badge->devicePixelRatioF()));
        badge->setToolTip(elementName);
        badge->setAccessibleName(elementName);
        badge->move(m_detailsIcon->width() - badgeSize - (index % columns) * pitch,
                    m_detailsIcon->height() - badgeSize - (index / columns) * pitch);
        badge->show();
    }
    const auto weakness = elementNames.isEmpty() ? QString{} : tr("Best elements: %1").arg(elementNames.join(tr(", ")));
    m_detailsIcon->setToolTip(weakness);
    m_detailsIcon->setAccessibleName(weakness);
}

void MonsterDetailsSheet::closeDetails()
{
    if (!isVisible())
        return;
    m_detailsAnimation->setDirection(QAbstractAnimation::Backward);
    m_detailsAnimation->start();
}

void MonsterDetailsSheet::positionDetailsSheet()
{
    const int sheetWidth = qMin(640, width() - 24);
    const int sheetHeight = m_detailsSheet->layout()->totalHeightForWidth(sheetWidth);
    const int bottom = height();
    // Animate a fraction instead of fixed coordinates so resizing and wrapped text stay in sync.
    const int offset = qRound((sheetHeight + 10) * m_detailsAnimation->currentValue().toDouble());
    m_detailsSheet->setGeometry((width() - sheetWidth) / 2, bottom - offset, sheetWidth, sheetHeight);
}

bool MonsterDetailsSheet::trapFocus(bool next)
{
    // Cycle between the sheet and its link without reaching the covered controls.
    if (isVisible()) {
        QWidget *target = window()->focusWidget() == m_detailsHunterRank
                              ? static_cast<QWidget *>(m_detailsSheet) : m_detailsHunterRank;
        target->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
        return true;
    }
    return false;
}

void MonsterDetailsSheet::mousePressEvent(QMouseEvent *event)
{
    // Consume outside clicks so dismissing the sheet never toggles a crown underneath.
    if (!m_detailsSheet->geometry().contains(event->position().toPoint())) {
        closeDetails();
        event->accept();
        return;
    }
    QFrame::mousePressEvent(event);
}

void MonsterDetailsSheet::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    positionDetailsSheet();
}

void MonsterDetailsSheet::setLinkColor(const QColor &color)
{
    auto colors = m_detailsHunterRank->palette();
    colors.setColor(QPalette::Link, color);
    m_detailsHunterRank->setPalette(colors);
}

#ifndef MONSTERDETAILSSHEET_H
#define MONSTERDETAILSSHEET_H

#include <QFrame>
#include <QPointer>
#include <QUrl>

class QLabel;
class QVariantAnimation;

namespace CrownProgress {
struct Monster;
}

class MonsterDetailsSheet : public QFrame
{
    Q_OBJECT

public:
    explicit MonsterDetailsSheet(QWidget *parent);
    void showMonster(const QString &name, const CrownProgress::Monster &monster);
    void setLinkColor(const QColor &color);
    bool trapFocus(bool next);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateElementBadges(const CrownProgress::Monster &monster);
    void closeDetails();
    void positionDetailsSheet();

    QFrame *m_detailsSheet;
    QLabel *m_detailsIcon;
    QLabel *m_detailsTitle;
    QLabel *m_detailsLocation;
    QLabel *m_detailsHunterRank;
    QUrl m_detailsQuestUrl;
    QVariantAnimation *m_detailsAnimation;
    QPointer<QWidget> m_detailsPreviousFocus;
};

#endif

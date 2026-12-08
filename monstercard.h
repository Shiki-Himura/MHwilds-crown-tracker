#ifndef MONSTERCARD_H
#define MONSTERCARD_H

#include <QFrame>

class QLabel;
class QPushButton;

namespace CrownProgress {
struct Monster;
}

class MonsterCard : public QFrame
{
    Q_OBJECT

public:
    static constexpr int MinimumWidth = 360;

    explicit MonsterCard(const CrownProgress::Monster &monster, QWidget *parent = nullptr);
    QString monsterName() const;
    int crownCount() const;
    QPair<bool, bool> crownStates() const;
    void setCrownState(bool small, bool large);

signals:
    void crownStateChanged();
    void detailsRequested();

private:
    void saveCrownState();
    void refreshStatus();

    const QString m_id;
    QLabel *m_name;
    QLabel *m_smallStatus;
    QLabel *m_largeStatus;
    QPushButton *m_small;
    QPushButton *m_large;
};

#endif // MONSTERCARD_H

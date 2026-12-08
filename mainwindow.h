#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class MonsterCard;
class MonsterDetailsSheet;
class QButtonGroup;
class QGridLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QScrollArea;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    static bool migrateLegacyProgress();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool focusNextPrevChild(bool next) override;

private slots:
    void on_actionQuit_triggered();
    void on_actionReset_Crowns_triggered();
    void on_actionAbout_triggered();

private:
    enum class Filter { All, Needed, Complete };

    void updateProgress();
    void layoutMonsterCards();
    int gridColumns() const;

    Ui::MainWindow *ui;
    QList<MonsterCard *> m_cards;
    QLabel *m_owned = nullptr;
    QLabel *m_needed = nullptr;
    QProgressBar *m_progress = nullptr;
    QLineEdit *m_search = nullptr;
    QButtonGroup *m_filters = nullptr;
    QScrollArea *m_scroll = nullptr;
    QGridLayout *m_grid = nullptr;
    QLabel *m_empty = nullptr;
    MonsterDetailsSheet *m_details = nullptr;
    int m_columns = 0;
};
#endif // MAINWINDOW_H

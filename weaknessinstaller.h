#ifndef WEAKNESSINSTALLER_H
#define WEAKNESSINSTALLER_H

#include <QDialog>
#include <QNetworkAccessManager>
#include <QTemporaryFile>

class QLabel;
class QProgressBar;
class QPushButton;

class WeaknessInstaller final : public QDialog
{
    Q_OBJECT

public:
    explicit WeaknessInstaller(QWidget *parent);
    void reject() override;

private:
    enum class Step { CheckFramework, InstallFramework, InstallMod };

    void browse();
    void downloadFramework();
    void chooseMod();
    void runWorker(Step step, const QString &archive = {});
    void fail(const QString &message);
    void updateControls();

    QLabel *folderLabel;
    QLabel *status;
    QPushButton *browseButton;
    QPushButton *frameworkButton;
    QPushButton *nexusButton;
    QPushButton *installButton;
    QPushButton *finishButton;
    QProgressBar *progress;
    QNetworkAccessManager network;
    QTemporaryFile download;
    QString gameFolder;
    bool busy = false;
    bool frameworkReady = false;
    bool verified = false;
};

#endif

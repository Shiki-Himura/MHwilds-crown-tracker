#ifndef WEAKNESSINSTALLER_H
#define WEAKNESSINSTALLER_H

#include <QDialog>
#include <QFile>
#include <QNetworkAccessManager>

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
    enum class Step { CheckFramework, InstallFramework, InstallMod, PreviewMod };

    void browseGameFolder();
    void checkFrameworkThenInstallMod(const QString &archive);
    void downloadFramework();
    void chooseMod();
    void runWorker(Step step, const QString &archive = {});
    void fail(const QString &message);
    void updateControls();

    QLabel *folderLabel;
    QLabel *status;
    QPushButton *browseButton;
    QPushButton *nexusButton;
    QPushButton *installButton;
    QPushButton *finishButton;
    QProgressBar *progress;
    QNetworkAccessManager network;
    QString frameworkArchivePath;
    QString helperScriptPath;
    QFile frameworkDownload;
    qint64 frameworkBytesWritten = 0;
    QString gameFolder;
    QString modFolder;
    QString pendingModArchive;
    bool frameworkChecked = false;
    bool busy = false;
    bool frameworkReady = false;
    bool verified = false;
};

#endif

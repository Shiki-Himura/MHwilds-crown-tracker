#include "weaknessinstaller.h"
#include "crownprogress.h"
#include "dashboardtheme.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QUuid>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkReply>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
const QUrl frameworkAsset(QStringLiteral(
    "https://github.com/praydog/REFramework/releases/latest/download/MHWILDS.zip"));
const QUrl nexusPage(QStringLiteral("https://www.nexusmods.com/monsterhunterwilds/mods/367"));
constexpr qint64 maxDownload = 128 * 1024 * 1024;
}

WeaknessInstaller::WeaknessInstaller(QWidget *parent)
    : QDialog(parent),
      folderLabel(new QLabel(tr("No game folder selected"), this)),
      status(new QLabel(this)),
      browseButton(new QPushButton(tr("Select game folder..."), this)),
      nexusButton(new QPushButton(tr("Open Nexus Mods"), this)),
      installButton(new QPushButton(tr("Select mod archive..."), this)),
      finishButton(new QPushButton(tr("Finish"), this)),
      progress(new QProgressBar(this))
{
    setObjectName(QStringLiteral("centralwidget"));
    setStyleSheet(DashboardTheme::styleSheet(CrownProgress::darkModeEnabled()));
    setWindowTitle(tr("WeaknessIndicator installer"));
    auto *title = new QLabel(tr("WeaknessIndicator"), this);
    title->setObjectName(QStringLiteral("dashboardTitle"));
    auto *instructions = new QLabel(tr(
        "Install the mod and its REFramework requirement into your selected game folder."), this);
    instructions->setObjectName(QStringLiteral("dashboardHint"));
    instructions->setWordWrap(true);
    folderLabel->setTextFormat(Qt::PlainText);
    folderLabel->setWordWrap(true);
    folderLabel->setObjectName(QStringLiteral("dashboardHint"));
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    auto *folderPanel = new QFrame(this);
    folderPanel->setObjectName(QStringLiteral("progressPanel"));
    auto *folderLayout = new QVBoxLayout(folderPanel);
    folderLayout->setContentsMargins(14, 12, 14, 12);
    folderLayout->setSpacing(8);
    auto *folderCaption = new QLabel(tr("INSTALL LOCATION"), folderPanel);
    folderCaption->setObjectName(QStringLiteral("neededCount"));
    auto *folderRow = new QHBoxLayout;
    folderRow->setSpacing(10);
    folderRow->addWidget(folderLabel, 1);
    folderRow->addWidget(browseButton);
    folderLayout->addWidget(folderCaption);
    folderLayout->addLayout(folderRow);

    auto *actions = new QFrame(this);
    actions->setObjectName(QStringLiteral("progressPanel"));
    auto *actionsLayout = new QHBoxLayout(actions);
    actionsLayout->setContentsMargins(14, 10, 14, 10);
    actionsLayout->setSpacing(10);
    actionsLayout->addWidget(nexusButton);
    actionsLayout->addStretch();
    actionsLayout->addWidget(installButton);
    for (auto *button : {browseButton, nexusButton, installButton, finishButton}) {
        button->setProperty("toolbarButton", true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(36);
    }
    finishButton->setText(tr("Close"));
    progress->setObjectName(QStringLiteral("crownProgress"));
    progress->setTextVisible(false);
    status->setObjectName(QStringLiteral("dashboardHint"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(12);
    layout->addWidget(title);
    layout->addWidget(instructions);
    layout->addWidget(folderPanel);
    layout->addWidget(actions);
    layout->addWidget(progress);
    layout->addWidget(status);
    layout->addWidget(finishButton, 0, Qt::AlignRight);
    progress->setValue(0);
    for (auto *button : {browseButton, nexusButton, installButton, finishButton})
        button->setAutoDefault(false);
    connect(browseButton, &QPushButton::clicked, this, &WeaknessInstaller::browseGameFolder);
    connect(installButton, &QPushButton::clicked, this, &WeaknessInstaller::chooseMod);
    connect(finishButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(nexusButton, &QPushButton::clicked, this, [this] {
        if (!QDesktopServices::openUrl(nexusPage))
            fail(tr("Could not open Nexus Mods. Visit %1 in your browser.").arg(nexusPage.toString()));
    });
    updateControls();
    resize(620, sizeHint().height());
}

void WeaknessInstaller::reject()
{
    if (!busy)
        QDialog::reject();
}

void WeaknessInstaller::updateControls()
{
    browseButton->setEnabled(!busy);
    nexusButton->setEnabled(!busy);
    installButton->setEnabled(!busy && !verified);
    finishButton->setEnabled(!busy && verified);
}

void WeaknessInstaller::fail(const QString &message)
{
    busy = false;
    verified = false;
    status->setText(message);
    progress->setRange(0, 100);
    progress->setValue(frameworkReady ? 50 : 0);
    updateControls();
}

void WeaknessInstaller::browseGameFolder()
{
    const auto selected = QFileDialog::getExistingDirectory(
        this, tr("Select Monster Hunter Wilds game folder"), gameFolder);
    if (selected.isEmpty())
        return;
    gameFolder = QDir::toNativeSeparators(QDir(selected).absolutePath());
    modFolder = gameFolder;
    frameworkReady = false;
    frameworkChecked = false;
    verified = false;
    progress->setValue(0);
    folderLabel->setText(gameFolder);
    status->setText(tr("Game folder selected. Download the mod from Nexus Mods, then select its ZIP."));
    updateControls();
}

void WeaknessInstaller::chooseMod()
{
    if (gameFolder.isEmpty()) {
        fail(tr("Select the game folder first."));
        return;
    }
    const auto archive = QFileDialog::getOpenFileName(this, tr("Select the WeaknessIndicator archive from Nexus Mods"),
                                                      {}, tr("Mod archives (*.zip *.rar);;ZIP archives (*.zip);;RAR archives (*.rar)"));
    if (!archive.isEmpty())
        checkFrameworkThenInstallMod(archive);
}

void WeaknessInstaller::checkFrameworkThenInstallMod(const QString &archive)
{
    if (gameFolder.isEmpty()) {
        fail(tr("Select the game folder first."));
        return;
    }
    pendingModArchive = archive;
    runWorker(Step::PreviewMod, archive);
}

void WeaknessInstaller::downloadFramework()
{
    if (frameworkArchivePath.isEmpty())
        frameworkArchivePath = QDir::temp().filePath(QStringLiteral("MonsterHunterCrownTracker-%1.zip")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    frameworkDownload.setFileName(frameworkArchivePath);
    if (!frameworkDownload.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        fail(tr("Could not create a temporary download: %1").arg(frameworkDownload.errorString()));
        return;
    }
    frameworkBytesWritten = 0;
    status->setText(tr("Downloading the official REFramework Wilds release..."));
    progress->setRange(0, 0);
    QNetworkRequest request(frameworkAsset);
    request.setTransferTimeout(30000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = network.get(request);
    auto writeData = [this, reply] {
        const auto bytes = reply->readAll();
        if (frameworkBytesWritten + bytes.size() > maxDownload)
            reply->setProperty("downloadError", tr("The REFramework download exceeds the size limit."));
        else if (frameworkDownload.write(bytes) != bytes.size())
            reply->setProperty("downloadError", tr("Could not save the REFramework download: %1").arg(frameworkDownload.errorString()));
        else
            frameworkBytesWritten += bytes.size();
    };
    connect(reply, &QNetworkReply::readyRead, this, [reply, writeData] {
        writeData();
        if (reply->property("downloadError").isValid())
            reply->abort();
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        if (total > 0) {
            progress->setRange(0, 100);
            progress->setValue(qMin(45, int(45 * received / total)));
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, writeData] {
        auto error = reply->property("downloadError").toString();
        if (error.isEmpty() && reply->error() == QNetworkReply::NoError) {
            writeData();
            error = reply->property("downloadError").toString();
            if (error.isEmpty() && !frameworkDownload.flush())
                error = tr("Could not save the REFramework download: %1").arg(frameworkDownload.errorString());
            if (error.isEmpty() && frameworkBytesWritten < 4)
                error = tr("The REFramework download is empty or incomplete.");
            if (error.isEmpty()) {
                QFile check(frameworkArchivePath);
                if (!check.open(QIODevice::ReadOnly))
                    error = tr("Could not verify the REFramework download: %1").arg(check.errorString());
                else {
                    const QByteArray signature = check.read(4);
                    if (signature != QByteArray::fromHex("504b0304") &&
                        signature != QByteArray::fromHex("504b0506") &&
                        signature != QByteArray::fromHex("504b0708"))
                        error = tr("The REFramework server did not return a ZIP archive. Check the download URL or network response.");
                }
            }
        } else if (error.isEmpty()) {
            error = tr("REFramework download failed: %1").arg(reply->errorString());
        }
        reply->deleteLater();
        frameworkDownload.close();
        const auto archive = frameworkArchivePath;
        if (!error.isEmpty()) {
            QFile::remove(frameworkArchivePath);
            frameworkArchivePath.clear();
            fail(error);
        } else {
            runWorker(Step::InstallFramework, archive);
        }
    });
}

void WeaknessInstaller::runWorker(Step step, const QString &archive)
{
    busy = true;
    verified = false;
    if (step != Step::InstallMod)
        frameworkReady = false;
    updateControls();
    QFile script(QStringLiteral(":/installer/install-weaknessindicator.ps1"));
    if (!script.open(QIODevice::ReadOnly)) {
        fail(tr("Could not read the installer helper: %1").arg(script.errorString()));
        return;
    }
    if (helperScriptPath.isEmpty())
        helperScriptPath = QDir::temp().filePath(QStringLiteral("MonsterHunterCrownTracker-%1.ps1")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    QFile helper(helperScriptPath);
    const QByteArray helperContents = script.readAll();
    if (!helper.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
        helper.write(helperContents) != helperContents.size() || !helper.flush()) {
        fail(tr("Could not prepare the installer helper: %1").arg(helper.errorString()));
        QFile::remove(helperScriptPath);
        helperScriptPath.clear();
        return;
    }
    helper.close();
    auto *worker = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MHW_INSTALL_FOLDER"), gameFolder);
    env.insert(QStringLiteral("MHW_MOD_FOLDER"), modFolder);
    env.insert(QStringLiteral("MHW_INSTALL_ARCHIVE"), QDir::toNativeSeparators(archive));
    env.insert(QStringLiteral("MHW_INSTALL_STEP"),
               step == Step::PreviewMod ? QStringLiteral("2") : QString::number(int(step)));
    const QString reportPath = QDir::temp().filePath(QStringLiteral("MonsterHunterCrownTracker-report-%1.txt")
        .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    if (step == Step::PreviewMod) {
        env.insert(QStringLiteral("MHW_PREVIEW_REPORT"), reportPath);
        env.insert(QStringLiteral("MHW_PREVIEW_ONLY"), QStringLiteral("1"));
    }
    worker->setProcessEnvironment(env);
    status->setText(step == Step::PreviewMod ? tr("Checking archive contents...")
                     : step == Step::CheckFramework ? tr("Checking REFramework...")
                                                    : tr("Installing and verifying files..."));
    progress->setRange(0, 0);
    connect(worker, &QProcess::readyReadStandardOutput, this, [this, worker, step] {
        while (worker->canReadLine()) {
            bool ok = false;
            const int percent = worker->readLine().trimmed().toInt(&ok);
            if (ok && percent >= 0 && percent <= 100) {
                progress->setRange(0, 100);
                progress->setValue(step == Step::InstallMod ? 50 + percent * 49 / 100
                                                           : 45 + percent * 4 / 100);
            }
        }
    });
    connect(worker, &QProcess::errorOccurred, this, [this, worker, step](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            fail(tr("Could not start the Windows installer helper: %1").arg(worker->errorString()));
            QFile::remove(helperScriptPath);
            helperScriptPath.clear();
            worker->deleteLater();
        }
    });
    connect(worker, &QProcess::finished, this, [this, worker, step, reportPath](int code, QProcess::ExitStatus outcome) {
        const auto error = QString::fromUtf8(worker->readAllStandardError()).trimmed();
        worker->deleteLater();
        QFile::remove(helperScriptPath);
        helperScriptPath.clear();
        if (step == Step::PreviewMod && (outcome != QProcess::NormalExit || code != 0))
            QFile::remove(reportPath);
        if (outcome == QProcess::NormalExit && code == 2 && step == Step::CheckFramework) {
            status->setText(tr("REFramework is missing. Downloading it now..."));
            downloadFramework();
        } else if (outcome != QProcess::NormalExit || code != 0) {
            if (step == Step::InstallFramework) {
                QFile::remove(frameworkArchivePath);
                frameworkArchivePath.clear();
            }
            if (step == Step::InstallMod && code == 3)
                frameworkReady = false;
            fail(error.isEmpty() ? tr("The installer helper failed (exit code %1).").arg(code) : error);
        } else if (step == Step::PreviewMod) {
            busy = false;
            frameworkReady = false;
            progress->setRange(0, 100);
            progress->setValue(0);
            const QString report = QString::fromUtf8([&] {
                QFile file(reportPath);
                if (!file.open(QIODevice::ReadOnly))
                    return QByteArray();
                return file.readAll();
            }()).trimmed();
            QFile::remove(reportPath);
            updateControls();
            if (report.isEmpty()) {
                fail(tr("The archive check completed without producing a report."));
            } else if (QMessageBox::question(this, tr("Review mod installation"), report +
                       tr("\n\nContinue with installation?"), QMessageBox::Yes | QMessageBox::No,
                       QMessageBox::Yes) == QMessageBox::Yes) {
                if (pendingModArchive.isEmpty()) {
                    fail(tr("The selected mod archive is no longer available. Select it again."));
                } else {
                    status->setText(tr("Checking REFramework before installation..."));
                    runWorker(Step::CheckFramework);
                }
            } else {
                pendingModArchive.clear();
                progress->setValue(0);
                status->setText(tr("Installation cancelled. Nothing was installed."));
                updateControls();
            }
        } else {
            if (step == Step::InstallFramework) {
                QFile::remove(frameworkArchivePath);
                frameworkArchivePath.clear();
            }
            busy = false;
            if (step == Step::CheckFramework) {
                frameworkReady = true;
                frameworkChecked = true;
            } else if (step == Step::InstallFramework) {
                frameworkReady = true;
                frameworkChecked = true;
            } else {
                frameworkReady = true;
            }
            verified = step == Step::InstallMod;
            progress->setRange(0, 100);
            progress->setValue(verified ? 100 : 50);
            status->setText(verified ? tr("Installation verified.")
                                     : tr("REFramework verified. Installing the selected mod..."));
            updateControls();
            if ((step == Step::CheckFramework || step == Step::InstallFramework) && !pendingModArchive.isEmpty()) {
                const auto modArchive = pendingModArchive;
                pendingModArchive.clear();
                runWorker(Step::InstallMod, modArchive);
            }
        }
    });
    const auto powershell = QDir(qEnvironmentVariable("SystemRoot")).filePath(
        QStringLiteral("System32/WindowsPowerShell/v1.0/powershell.exe"));
    worker->start(powershell, {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                               QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                               QStringLiteral("-File"), helperScriptPath});
}

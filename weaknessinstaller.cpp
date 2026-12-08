#include "weaknessinstaller.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkReply>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtEndian>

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
      browseButton(new QPushButton(tr("Browse..."), this)),
      frameworkButton(new QPushButton(tr("Install REFramework"), this)),
      nexusButton(new QPushButton(tr("Open Nexus Mods"), this)),
      installButton(new QPushButton(tr("Install"), this)),
      finishButton(new QPushButton(tr("Finish"), this)),
      progress(new QProgressBar(this))
{
    setWindowTitle(tr("WeaknessIndicator installer"));
    auto *instructions = new QLabel(tr(
        "Close Monster Hunter Wilds before installing. Select the folder containing "
        "MonsterHunterWilds.exe, install REFramework, then download the WeaknessIndicator ZIP "
        "from Nexus Mods and select the ZIP with Install. The installer places any .pak files "
        "directly in the game's pak_mods folder, keeping their original names. Nothing is overwritten."), this);
    instructions->setWordWrap(true);
    folderLabel->setTextFormat(Qt::PlainText);
    folderLabel->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    auto *folderRow = new QHBoxLayout;
    folderRow->addWidget(folderLabel, 1);
    folderRow->addWidget(browseButton);
    auto *modRow = new QHBoxLayout;
    modRow->addWidget(nexusButton);
    modRow->addStretch();
    modRow->addWidget(installButton);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(instructions);
    layout->addLayout(folderRow);
    layout->addWidget(frameworkButton, 0, Qt::AlignLeft);
    layout->addLayout(modRow);
    layout->addWidget(progress);
    layout->addWidget(status);
    layout->addWidget(finishButton, 0, Qt::AlignRight);
    progress->setValue(0);
    for (auto *button : {browseButton, frameworkButton, nexusButton, installButton, finishButton})
        button->setAutoDefault(false);
    connect(browseButton, &QPushButton::clicked, this, &WeaknessInstaller::browse);
    connect(frameworkButton, &QPushButton::clicked, this, [this] { runWorker(Step::CheckFramework); });
    connect(installButton, &QPushButton::clicked, this, &WeaknessInstaller::chooseMod);
    connect(finishButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(nexusButton, &QPushButton::clicked, this, [this] {
        if (!QDesktopServices::openUrl(nexusPage))
            fail(tr("Could not open Nexus Mods. Visit %1 in your browser.").arg(nexusPage.toString()));
    });
    updateControls();
    resize(520, sizeHint().height());
}

void WeaknessInstaller::reject()
{
    if (!busy)
        QDialog::reject();
}

void WeaknessInstaller::updateControls()
{
    browseButton->setEnabled(!busy);
    frameworkButton->setEnabled(!busy && !gameFolder.isEmpty() && !verified);
    nexusButton->setEnabled(!busy);
    installButton->setEnabled(!busy && frameworkReady && !verified);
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

void WeaknessInstaller::browse()
{
    const auto selected = QFileDialog::getExistingDirectory(this, tr("Select Monster Hunter Wilds"), gameFolder);
    if (selected.isEmpty())
        return;
    gameFolder.clear();
    frameworkReady = false;
    verified = false;
    progress->setValue(0);
    const QFileInfo executable(QDir(selected).filePath(QStringLiteral("MonsterHunterWilds.exe")));
    if (!executable.isFile() || executable.size() == 0) {
        folderLabel->setText(tr("No game folder selected"));
        fail(tr("Select the folder containing MonsterHunterWilds.exe."));
        return;
    }
    gameFolder = QDir::toNativeSeparators(QDir(selected).absolutePath());
    folderLabel->setText(gameFolder);
    status->setText(tr("Game folder selected. Check or install REFramework."));
    updateControls();
}

void WeaknessInstaller::chooseMod()
{
    const auto archive = QFileDialog::getOpenFileName(this, tr("Select the WeaknessIndicator ZIP from Nexus Mods"),
                                                      {}, tr("ZIP archives (*.zip)"));
    if (!archive.isEmpty())
        runWorker(Step::InstallMod, archive);
}

void WeaknessInstaller::downloadFramework()
{
    if (!download.open()) {
        fail(tr("Could not create a temporary download: %1").arg(download.errorString()));
        return;
    }
    status->setText(tr("Downloading the official REFramework Wilds release..."));
    progress->setRange(0, 0);
    QNetworkRequest request(frameworkAsset);
    request.setTransferTimeout(30000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = network.get(request);
    auto writeData = [this, reply] {
        const auto bytes = reply->readAll();
        if (download.size() + bytes.size() > maxDownload)
            reply->setProperty("downloadError", tr("The REFramework download exceeds the size limit."));
        else if (download.write(bytes) != bytes.size())
            reply->setProperty("downloadError", tr("Could not save the REFramework download: %1").arg(download.errorString()));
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
            if (error.isEmpty() && !download.flush())
                error = tr("Could not save the REFramework download: %1").arg(download.errorString());
        } else if (error.isEmpty()) {
            error = tr("REFramework download failed: %1").arg(reply->errorString());
        }
        reply->deleteLater();
        const auto archive = download.fileName();
        download.close();
        if (!error.isEmpty()) {
            download.remove();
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
        if (step == Step::InstallFramework)
            download.remove();
        fail(tr("Could not read the installer helper: %1").arg(script.errorString()));
        return;
    }
    const auto source = QString::fromUtf8(script.readAll());
    QByteArray encoded(source.size() * 2, Qt::Uninitialized);
    qToLittleEndian<quint16>(source.utf16(), source.size(), encoded.data());
    auto *worker = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MHW_INSTALL_FOLDER"), gameFolder);
    env.insert(QStringLiteral("MHW_INSTALL_ARCHIVE"), QDir::toNativeSeparators(archive));
    env.insert(QStringLiteral("MHW_INSTALL_STEP"), QString::number(int(step)));
    worker->setProcessEnvironment(env);
    status->setText(step == Step::CheckFramework ? tr("Checking REFramework...")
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
            if (step == Step::InstallFramework)
                download.remove();
            fail(tr("Could not start the Windows installer helper: %1").arg(worker->errorString()));
            worker->deleteLater();
        }
    });
    connect(worker, &QProcess::finished, this, [this, worker, step](int code, QProcess::ExitStatus outcome) {
        const auto error = QString::fromUtf8(worker->readAllStandardError()).trimmed();
        worker->deleteLater();
        if (step == Step::InstallFramework)
            download.remove();
        if (outcome == QProcess::NormalExit && code == 2 && step == Step::CheckFramework) {
            downloadFramework();
        } else if (outcome != QProcess::NormalExit || code != 0) {
            if (step == Step::InstallMod && code == 3)
                frameworkReady = false;
            fail(error.isEmpty() ? tr("The installer helper failed (exit code %1).").arg(code) : error);
        } else {
            busy = false;
            frameworkReady = true;
            verified = step == Step::InstallMod;
            progress->setRange(0, 100);
            progress->setValue(verified ? 100 : 50);
            status->setText(verified ? tr("Installation verified.") : tr("REFramework verified. Select the WeaknessIndicator ZIP."));
            updateControls();
        }
    });
    const auto powershell = QDir(qEnvironmentVariable("SystemRoot")).filePath(
        QStringLiteral("System32/WindowsPowerShell/v1.0/powershell.exe"));
    worker->start(powershell, {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                               QStringLiteral("-EncodedCommand"), QString::fromLatin1(encoded.toBase64())});
}

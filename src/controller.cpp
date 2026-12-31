// SPDX-License-Identifier: GPL-2.0-or-later
#include "controller.h"
#include "desktop.h"

#include <QDir>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QScreen>
#include <QSettings>
#include <QtConcurrentRun>

Controller::Controller(const QStringList &temporaryFolders)
    : folders(QSettings().value("folders").toStringList()), temporary(temporaryFolders) {
    connect(&job, &QFutureWatcher<Catalog>::finished, this, [this] {
        catalog = job.result();
        monitor();
        scanning = false;
        emit catalogChanged();
        emit busyChanged();
        if (rescan)
            refresh();
    });
    poll.setInterval(500);
    connect(&poll, &QTimer::timeout, this, [this] {
        const auto state = Plasma::playback(request);
        if (state == "loading" && ++attempts < 40)
            return;
        poll.stop();
        if (state == "playing")
            status = "Playback started on " + request.display.name;
        else if (state == "paused")
            status = "Playback started paused on " + request.display.name;
        else if (state == "error")
            status = "Playback failed on " + request.display.name +
                     ". Try Live preview or restore your previous wallpaper.";
        else if (state == "changed")
            status = "The active desktop changed.";
        else
            status = "No frame confirmed on " + request.display.name +
                     ". Try Live preview or restore your previous wallpaper.";
        emit playbackChanged();
    });
    debounce.setSingleShot(true);
    debounce.setInterval(1500);
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this] { debounce.start(); });
    connect(&watcher, &QFileSystemWatcher::fileChanged, this, [this] { debounce.start(); });
    connect(&debounce, &QTimer::timeout, this, &Controller::refresh);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &Controller::updateDesktop);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &Controller::updateDesktop);
    player.setProcessChannelMode(QProcess::ForwardedChannels);
    connect(&player, &QProcess::errorOccurred, this, [this] {
        emit message("The preview process failed. Check the renderer and graphics driver.", true);
    });
    connect(&player, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && code != 0)
            emit message("Cannot open this preview. Refresh and check the project files.", true);
    });
    connect(qGuiApp, &QCoreApplication::aboutToQuit, this, [this] {
        if (player.state() != QProcess::NotRunning) {
            player.terminate();
            player.waitForFinished(1200);
        }
    });
}

QString Controller::notices() const {
    QString text;
    for (const auto &name : {":/THIRD_PARTY_LICENSES.md", ":/LICENSE"}) {
        QFile file(name);
        if (file.open(QFile::ReadOnly))
            text += QString::fromUtf8(file.readAll()) + "\n";
    }
    return text;
}

void Controller::monitor() {
    const auto old = watcher.directories() + watcher.files();
    if (!old.isEmpty())
        watcher.removePaths(old);
    QStringList paths = folders + temporary;
    for (const auto &lib : catalog.libraries) {
        const auto apps = lib + "/steamapps/";
        paths << apps + "libraryfolders.vdf" << apps + "workshop/appworkshop_431960.acf"
              << apps + "appmanifest_431960.acf" << apps + "workshop/content"
              << apps + "workshop/content/431960" << apps + "common/wallpaper_engine/projects/myprojects";
    }
    paths.removeDuplicates();
    for (const auto &path : paths)
        if (QFileInfo::exists(path))
            watcher.addPath(path);
}

void Controller::refresh() {
    if (scanning) {
        rescan = true;
        return;
    }
    scanning = true;
    rescan = false;
    emit busyChanged();
    updateDesktop();
    job.setFuture(QtConcurrent::run(discover, steamRoots(QDir::homePath()), folders + temporary));
}

void Controller::updateDesktop() {
    connectors.clear();
    saved.clear();
    for (const auto &display : Plasma::displays(issue)) {
        connectors.append(display.name);
        if (Plasma::canRestore(display))
            saved.append(display.name);
    }
    module = !Desktop::localModules().isEmpty();
    enabled = Desktop::installed();
    webEnabled = Desktop::installed(true);
    emit desktopChanged();
}

bool Controller::webAvailable() const {
    return QFileInfo(QLibraryInfo::path(QLibraryInfo::QmlImportsPath) + "/QtWebEngine/qmldir").isFile();
}

bool Controller::enableDesktop(bool web) {
    const auto error = Desktop::install(web);
    updateDesktop();
    if (!error.isEmpty())
        emit message(error, true);
    return error.isEmpty() && (web ? webEnabled : enabled);
}

void Controller::saveFolders() {
    QSettings().setValue("folders", folders);
    emit catalogChanged();
    refresh();
}

void Controller::addFolder(const QUrl &url) {
    if (!url.isLocalFile())
        return;
    const auto folder = QFileInfo(url.toLocalFile()).canonicalFilePath();
    if (folder.isEmpty() || folders.contains(folder))
        return;
    folders.append(folder);
    saveFolders();
}

void Controller::removeFolder(const QString &path) {
    folders.removeAll(path);
    saveFolders();
}

Project Controller::validate(const QString &folder) {
    for (const auto &entry : std::as_const(catalog.projects)) {
        if (folder != entry.folder)
            continue;
        auto project = readProject(folder, entry.origin, entry.library);
        if (project.folder == folder && project.type == entry.type && project.source == entry.source &&
            project.playable())
            return project;
    }
    emit message("Project missing, changed or unsupported. Refresh the library.", true);
    return {};
}

void Controller::preview(const QString &folder, bool muted, int volume) {
    auto project = validate(folder);
    if (project.folder.isEmpty())
        return;
    if (player.state() != QProcess::NotRunning) {
        emit message("Close the current preview to open another.", true);
        return;
    }
    QStringList args{"--preview", folder, "--volume", QString::number(volume)};
    if (!muted)
        args << "--unmute";
    if (!project.library.isEmpty())
        args << "--library" << project.library;
    player.start(QCoreApplication::applicationFilePath(), args);
}

void Controller::apply(const QString &folder, const QString &connector, int mode, int fps, bool pause,
                       bool muted, bool reactive, int volume) {
    auto project = validate(folder);
    if (project.folder.isEmpty())
        return;
    updateDesktop();
    if (!issue.isEmpty()) {
        emit message(issue, true);
        return;
    }
    poll.stop();
    playbackFolder = folder;
    playbackDisplay = connector;
    const auto error = Plasma::apply(connector, project, {mode, fps, pause, muted, reactive, volume}, request);
    updateDesktop();
    if (error.isEmpty()) {
        attempts = 0;
        status = "Waiting for the first frame on " + connector + "…";
        poll.start();
    } else {
        status = error;
    }
    emit playbackChanged();
}

void Controller::restore(const QString &connector) {
    poll.stop();
    status.clear();
    emit playbackChanged();
    const auto error = Plasma::restore(connector);
    updateDesktop();
    emit message(error.isEmpty() ? "Previous wallpaper restored on " + connector : error, !error.isEmpty());
}

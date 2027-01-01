// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktop.h"

#include <QDir>
#include <QFile>
#include <QMap>
#include <QStandardPaths>
#include <QTemporaryDir>

namespace Desktop {
namespace {
QString dataDir() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
}

QByteArray read(const QString &path) {
    QFile file(path);
    return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
}

bool hasLocalModule(const QString &base) {
    return !base.isEmpty() && QFileInfo(base + "/BridgeScene/qmldir").isFile() &&
           QFileInfo(base + "/BridgeScene/libBridgeScene.so").isFile() &&
           QFileInfo(base + "/BridgeScene/NOTICES.txt").isFile();
}

QString stamp(const QString &modules, bool web) {
    const auto kind = web ? "web" : (modules.isEmpty() ? "video" : "scene");
    return QStringLiteral("Wallpaper Bridge " BRIDGE_VERSION "/") + kind;
}

const QString ui = "/contents/ui/";

QMap<QString, QString> filesFor(const QString &modules, bool web) {
    QMap<QString, QString> files;
    for (const auto &name :
         {"/metadata.json", "/contents/config/main.xml", "/contents/ui/config.qml", "/contents/ui/main.qml",
          "/contents/ui/Fullscreen.qml", "/contents/ui/StartupCover.qml"})
        files.insert(name, QString(":/plasma") + name);
    if (web) {
        files.insert("/metadata.json", ":/plasma/web.json");
        files.insert(ui + "WebPlayer.qml", ":/ui/WebPlayer.qml");
    } else {
        files.insert(ui + "VideoPlayer.qml", ":/ui/VideoPlayer.qml");
    }
    files.insert("/LICENSE", ":/LICENSE");
    files.insert("/THIRD_PARTY_LICENSES.md", ":/THIRD_PARTY_LICENSES.md");
    if (!modules.isEmpty()) {
        const auto source = modules + "/BridgeScene/";
        for (const auto &name : {"libBridgeScene.so", "qmldir", "NOTICES.txt"})
            files.insert(ui + "BridgeScene/" + name, source + name);
        files.insert(ui + "Scene.qml", ":/ui/DesktopScene.qml");
    }
    return files;
}
} // namespace

QString packagePath(bool web) {
    return dataDir() + "/plasma/wallpapers/" + (web ? webPluginId : pluginId);
}

QString localModules() {
    // Only the launcher sets this override. Never copy a native module from
    // a Steam project, the working directory or a generic QML search path.
    const auto checkout = qEnvironmentVariable("WALLPAPER_BRIDGE_MODULES");
    if (QDir::isAbsolutePath(checkout) && hasLocalModule(checkout))
        return checkout;
    const auto local = dataDir() + "/wallpaper-bridge/modules";
    if (hasLocalModule(local))
        return local;
    if (QFileInfo(packagePath()).isSymLink() ||
        !read(packagePath() + "/bridge-version").startsWith("Wallpaper Bridge "))
        return {};
    const auto deployed = packagePath() + "/contents/ui";
    return hasLocalModule(deployed) ? deployed : QString();
}

bool installed(bool web) {
    const auto path = packagePath(web);
    const auto modules = web ? QString() : localModules();
    if (QFileInfo(path).isSymLink() || read(path + "/bridge-version") != stamp(modules, web).toUtf8())
        return false;
    const auto files = filesFor(modules, web);
    for (const auto &[name, source] : files.asKeyValueRange()) {
        const auto dest = path + name;
        const QFileInfo info(dest);
        if (!info.isFile() || info.isSymLink() || !info.isReadable())
            return false;
        // A rebuilt local module or a changed QML file needs redeployment,
        // even if the app version stayed the same during development.
        if (source != dest && (QFileInfo(source).size() != info.size() || read(source) != read(dest)))
            return false;
    }
    return true;
}

QString install(bool web) {
    if (installed(web))
        return {};
    const auto path = packagePath(web);
    const auto parent = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(parent))
        return "Cannot create your Plasma wallpapers folder.";
    const bool update = QFileInfo::exists(path);
    if (QFileInfo(path).isSymLink() ||
        (update && !read(path + "/bridge-version").startsWith("Wallpaper Bridge ")))
        return "An unmanaged folder already exists at " + path + ". It was left untouched.";
    const auto modules = web ? QString() : localModules();
    QTemporaryDir stage(parent + "/.bridge-XXXXXX");
    const auto dir = stage.path() + "/package";
    if (!stage.isValid())
        return "Cannot stage the desktop component.";
    // Keep playback self-contained, including after this checkout moves.
    const auto filesToInstall = filesFor(modules, web);
    for (const auto &[name, source] : filesToInstall.asKeyValueRange()) {
        const auto dest = dir + name;
        if (!QDir().mkpath(QFileInfo(dest).absolutePath()) || !QFile::copy(source, dest))
            return "Cannot install the wallpaper component file " + name;
    }
    QFile marker(dir + "/bridge-version");
    const auto version = stamp(modules, web).toUtf8();
    if (!marker.open(QFile::WriteOnly) || marker.write(version) != version.size() || !marker.flush())
        return "Cannot write the desktop version.";
    marker.close();
    QDir files;
    const auto old = stage.path() + "/previous";
    if (update && !files.rename(path, old))
        return "Cannot move the previous Bridge wallpaper component.";
    if (!files.rename(dir, path)) {
        if (update && !files.rename(old, path)) {
            stage.setAutoRemove(false);
            return "Setup failed. The previous component was saved at " + old;
        }
        return "Cannot install the wallpaper component in " + parent;
    }
    return {};
}
} // namespace Desktop

// SPDX-License-Identifier: GPL-2.0-or-later
#include "plasma.h"
#include "desktop.h"
#include "web.h"
#include <QStandardPaths>
#include <QUuid>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScreen>
#include <QSettings>
#include <QUrl>

namespace Plasma {
namespace {
QDBusMessage call(const QString &method, const QVariantList &args) {
    auto message =
        QDBusMessage::createMethodCall("org.kde.plasmashell", "/PlasmaShell", "org.kde.PlasmaShell", method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
}

QVariantMap current(const Display &display) {
    QDBusReply<QVariantMap> reply = call("wallpaper", {uint(display.index)});
    return reply.value();
}

Display resolve(const QString &name, QString &error) {
    for (const Display &display : displays(error))
        if (display.name == name)
            return display;
    if (error.isEmpty())
        error = "Display disconnected. Refresh the library and choose a display.";
    return {};
}

QString change(const Display &display, const QString &plugin, const QVariantMap &values) {
    const auto reply = call("setWallpaper", {plugin, values, uint(display.index)});
    if (reply.type() == QDBusMessage::ErrorMessage)
        return reply.errorMessage();
    // Plasma's setter returns void, even when it rejects a display.
    const auto after = current(display);
    if (after.value("wallpaperPlugin") != plugin)
        return "Plasma did not confirm the wallpaper change.";
    if (values.contains("Project") && after.value("Project") != values.value("Project"))
        return "Plasma could not load the renderer configuration. Check the plugin and restore if needed.";
    return {};
}
} // namespace

QString Display::key() const {
    return "restore/" + activity + "/" + QString::fromLatin1(QUrl::toPercentEncoding(name));
}

QList<Display> displays(QString &error) {
    error.clear();
    QStringList names;
    for (auto *screen : QGuiApplication::screens())
        names.append(screen->name());
    // Plasma screen indices follow KDE output priority, not Qt enumeration.
    // Only the JSON-encoded connector list enters this read-only script.
    const auto encoded = QJsonDocument(QJsonArray::fromStringList(names)).toJson(QJsonDocument::Compact);
    const QString script =
        "print(JSON.stringify({activity:currentActivity(),ids:" + QString::fromUtf8(encoded) +
        ".map(function(name){return screenForConnector(name)})}))";
    QDBusReply<QString> reply = call("evaluateScript", {script});
    const auto info = QJsonDocument::fromJson(reply.value().toUtf8()).object();
    const auto ids = info.value("ids").toArray();
    QList<Display> result;
    for (int i = 0; i < ids.size() && i < names.size(); ++i) {
        const int id = ids.at(i).toInt(-1);
        if (id >= 0)
            result.append({names.at(i), id, info.value("activity").toString()});
    }
    if (result.isEmpty())
        error =
            "No Plasma display found. Applying wallpapers needs KDE Plasma 6 with desktop scripting enabled.";
    return result;
}

QVariantMap parameters(const Project &project, const Options &options, const QString &requestId) {
    // One config key lets Plasma apply a complete project without momentarily
    // pairing a new scene with an old asset library or audio settings.
    const QJsonObject data{
        {"source", QUrl::fromLocalFile(project.source).toString(QUrl::FullyEncoded)},
        {"preview", QUrl::fromLocalFile(project.preview).toString(QUrl::FullyEncoded)},
        {"assets", QUrl::fromLocalFile(project.library + "/steamapps/common/wallpaper_engine/assets")
                       .toString(QUrl::FullyEncoded)},
        {"type", project.type},
        {"request", requestId},
        {"mode", options.mode},
        {"fps", options.fps},
        {"muted", options.muted},
        {"volume", qBound(0, options.volume, 100)},
        {"pauseFullscreen", options.pauseFullscreen},
        {"reactive", options.reactive}};
    return {{"Project", QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact))}};
}

QString apply(const QString &connector, const Project &project, const Options &options, Request &request) {
    if (!project.playable())
        return "Choose a playable project.";
    if (!Desktop::installed(project.type == "web"))
        return "Enable desktop playback first.";
    if (project.type == "scene" && Desktop::localModules().isEmpty())
        return "Scene support is missing.";
    QString error;
    const auto display = resolve(connector, error);
    if (!error.isEmpty())
        return error;
    const auto previous = current(display);
    const auto plugin = previous.value("wallpaperPlugin").toString();
    if (plugin.isEmpty())
        return "Cannot read this display’s wallpaper. An up-to-date Plasma 6 session is required.";
    request = {display, QUuid::createUuid().toString(QUuid::WithoutBraces)};
    auto playback = project;
    if (project.type == "scene") {
        // A missing or unwritable cache must never prevent playback.
        const auto cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        QDir().mkpath(cache + "/wallpaper-bridge");
    }
    if (project.type == "web") {
        const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        playback.source = Web::snapshot(project.source, data + "/wallpaper-bridge/web");
        if (playback.source.isEmpty())
            return "Could not prepare the local web wallpaper.";
    }
    const auto values = parameters(playback, options, request.id);
    QSettings settings;
    // The web player has its own package so existing 0.2 desktops can
    // switch to it without restarting Plasma or replacing a running player.
    // Preserve the original restore point across both Bridge packages.
    // Plasma stores separate settings groups per wallpaper plugin. Re-selecting
    // the old plugin restores its settings. For an existing renderer, snapshot
    // only the keys this application changes.
    if (!Desktop::owns(plugin) || !canRestore(display)) {
        QVariantMap backup;
        if (Desktop::owns(plugin)) {
            for (const auto &key : values.keys())
                if (previous.contains(key))
                    backup.insert(key, previous.value(key));
        }
        settings.setValue(display.key(), QVariantMap{{"plugin", plugin}, {"values", backup}});
        settings.sync();
        if (settings.status() != QSettings::NoError)
            return "Cannot save the previous wallpaper. Check your settings directory.";
    }
    return change(display, project.type == "web" ? Desktop::webPluginId : Desktop::pluginId, values);
}

QString playback(const Request &request) {
    const auto after = current(request.display);
    if (!Desktop::owns(after.value("wallpaperPlugin").toString()))
        return "changed";
    const auto state = after.value("Playback").toString();
    const auto prefix = request.id + "|";
    if (state.startsWith(prefix))
        return state.mid(prefix.size());
    return "loading";
}

bool canRestore(const Display &display) {
    return QSettings().contains(display.key());
}

QString restore(const QString &connector) {
    QString error;
    const auto display = resolve(connector, error);
    if (!error.isEmpty())
        return error;
    QSettings settings;
    const auto backup = settings.value(display.key()).toMap();
    if (backup.value("plugin").toString().isEmpty())
        return "No previous wallpaper saved for this display and activity.";
    if (!Desktop::owns(current(display).value("wallpaperPlugin").toString()))
        return "Another wallpaper is active. Leaving it unchanged.";
    error = change(display, backup.value("plugin").toString(), backup.value("values").toMap());
    if (error.isEmpty())
        settings.remove(display.key());
    return error;
}
} // namespace Plasma

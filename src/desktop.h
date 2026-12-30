// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

namespace Desktop {
inline const QString pluginId = "io.github.wallpaperbridge.desktop";

// A separate ID forces Plasma to instantiate the interactive player even
// when the 0.3.0 QML component is still cached in a running desktop session.
inline const QString legacyWebPluginId = "io.github.wallpaperbridge.web";
inline const QString webPluginId = "io.github.wallpaperbridge.webview";
inline bool owns(const QString &id) {
    return id == pluginId || id == webPluginId || id == legacyWebPluginId;
}

QString packagePath(bool web = false);
QString localModules();
bool installed(bool web = false);
QString install(bool web = false);
} // namespace Desktop

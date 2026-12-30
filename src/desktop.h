// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

namespace Desktop {
inline const QString pluginId = "io.github.wallpaperbridge.desktop";

QString packagePath();
QString localModules();
bool installed();
QString install();
} // namespace Desktop

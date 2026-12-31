// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "catalog.h"

namespace Plasma {
struct Options {
    int mode = 1;
    int fps = 30;
    bool pauseFullscreen = true;
    bool muted = true;
    bool reactive = false;
    int volume = 100;
};

struct Display {
    QString name;
    int index = -1;
    QString activity;
    QString key() const;
};

struct Request {
    Display display;
    QString id;
};

QList<Display> displays(QString &error);
QVariantMap parameters(const Project &project, const Options &options, const QString &requestId);
QString apply(const QString &connector, const Project &project, const Options &options, Request &request);
QString playback(const Request &request);
bool canRestore(const Display &display);
QString restore(const QString &connector);
} // namespace Plasma

// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QStringList>
#include <QVariantMap>

struct Project {
    QString folder, title, type, origin, source, preview, library, problem;
    bool playable() const {
        return problem.isEmpty() && !source.isEmpty() &&
               (type == "video" || type == "scene" || type == "web");
    }
    QVariantMap details() const;
};

struct Catalog {
    QList<Project> projects;
    QStringList libraries;
    QStringList warnings;
    QString engine;
    QVariantList items() const;
};

QStringList steamRoots(const QString &home);
Catalog discover(const QStringList &roots, const QStringList &extras = {});
Project readProject(const QString &folder, const QString &origin, const QString &library);

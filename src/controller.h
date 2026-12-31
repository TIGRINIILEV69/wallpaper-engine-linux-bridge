// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "plasma.h"
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QProcess>
#include <QTimer>
#include <QUrl>

class Controller : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString notices READ notices CONSTANT)
    Q_PROPERTY(QVariantList items READ items NOTIFY catalogChanged)
    Q_PROPERTY(QStringList libraries READ libraries NOTIFY catalogChanged)
    Q_PROPERTY(QStringList extras READ extras NOTIFY catalogChanged)
    Q_PROPERTY(QStringList warnings READ warnings NOTIFY catalogChanged)
    Q_PROPERTY(QString engine READ engine NOTIFY catalogChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QStringList screens READ screens NOTIFY desktopChanged)
    Q_PROPERTY(QString desktopIssue READ desktopIssue NOTIFY desktopChanged)
    Q_PROPERTY(bool webAvailable READ webAvailable CONSTANT)
    Q_PROPERTY(bool webEnabled READ webDesktopEnabled NOTIFY desktopChanged)
    Q_PROPERTY(bool desktopEnabled READ desktopEnabled NOTIFY desktopChanged)
    Q_PROPERTY(QString playbackStatus READ playbackStatus NOTIFY playbackChanged)
    Q_PROPERTY(QString playbackFolder MEMBER playbackFolder NOTIFY playbackChanged)
    Q_PROPERTY(QString playbackDisplay MEMBER playbackDisplay NOTIFY playbackChanged)
    Q_PROPERTY(bool applying READ applying NOTIFY playbackChanged)
    Q_PROPERTY(bool scenePreview READ scenePreview NOTIFY desktopChanged)
    Q_PROPERTY(QStringList restorable READ restorable NOTIFY desktopChanged)
  public:
    explicit Controller(const QStringList &temporary = {});
    QString notices() const;
    QVariantList items() const { return catalog.items(); }
    QStringList libraries() const { return catalog.libraries; }
    QStringList extras() const { return folders; }
    QStringList warnings() const { return catalog.warnings; }
    QString engine() const { return catalog.engine; }
    bool busy() const { return scanning; }
    QStringList screens() const { return connectors; }
    QStringList restorable() const { return saved; }
    QString desktopIssue() const { return issue; }
    bool desktopEnabled() const { return enabled; }
    QString playbackStatus() const { return status; }
    bool applying() const { return poll.isActive(); }
    bool webDesktopEnabled() const { return webEnabled; }
    bool webAvailable() const;
    Q_INVOKABLE bool enableDesktop(bool web);
    bool scenePreview() const { return module; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void updateDesktop();
    Q_INVOKABLE void addFolder(const QUrl &url);
    Q_INVOKABLE void removeFolder(const QString &path);
    Q_INVOKABLE void preview(const QString &folder, bool muted, int volume);
    Q_INVOKABLE void apply(const QString &folder, const QString &connector, int mode, int fps, bool pause,
                           bool muted, bool reactive, int volume);
    Q_INVOKABLE void restore(const QString &connector);
  signals:
    void catalogChanged();
    void busyChanged();
    void desktopChanged();
    void playbackChanged();
    void message(const QString &text, bool error);

  private:
    Project validate(const QString &folder);
    void saveFolders();
    void monitor();
    Catalog catalog;
    QStringList folders, temporary, connectors, saved;
    bool enabled = false, webEnabled = false;
    QString status, playbackFolder, playbackDisplay;
    Plasma::Request request;
    int attempts = 0;
    QTimer poll;
    QString issue;
    bool module = false, scanning = false, rescan = false;
    QFutureWatcher<Catalog> job;
    QFileSystemWatcher watcher;
    QTimer debounce;
    QProcess player;
};

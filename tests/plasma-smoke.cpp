// SPDX-License-Identifier: GPL-2.0-or-later
#include "controller.h"
#include "desktop.h"

#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScreen>
#include <QTest>

class PlasmaTest : public QObject {
    Q_OBJECT
  private slots:
    void playAndRestore();
};

void PlasmaTest::playAndRestore() {
    const auto home = QDir::homePath();
    QVERIFY(home.startsWith("/tmp/bridge-test."));
    QCOMPARE(qEnvironmentVariable("XDG_CONFIG_HOME"), home + "/.config");
    QCOMPARE(qEnvironmentVariable("XDG_DATA_HOME"), home + "/.local/share");
    QCOMPARE(qEnvironmentVariable("XDG_RUNTIME_DIR"), home + "/runtime");
    QCOMPARE(qEnvironmentVariable("WAYLAND_DISPLAY"), "wayland-test");
    QCOMPARE(qGuiApp->screens().size(), 2);
    QString error;
    const auto displays = Plasma::displays(error);
    QVERIFY2(displays.size() == 2, qPrintable(error));
    for (const auto &display : displays) {
        qInfo() << display.name << display.index;
        QVERIFY(display.name.startsWith("Virtual-"));
    }
    const bool secondary = qEnvironmentVariableIsSet("TEST_SECONDARY");
    const auto target = secondary ? displays.last() : displays.first();
    const auto other = secondary ? displays.first() : displays.last();
    QDBusInterface shell("org.kde.plasmashell", "/PlasmaShell", "org.kde.PlasmaShell");
    const auto current = [&](const Plasma::Display &d) {
        QDBusReply<QVariantMap> reply = shell.call("wallpaper", uint(d.index));
        return reply.value();
    };
    const auto before = current(target);
    const auto unchanged = current(other);
    QVERIFY(!before.value("wallpaperPlugin").toString().isEmpty());
    const auto film = home + "/film";
    const auto library = qEnvironmentVariable("TEST_LIBRARY");
    const auto broken = home + "/broken";
    QStringList folders{film, broken};
    if (!library.isEmpty())
        folders << library;
    Controller controller(folders);
    connect(&controller, &Controller::message, this, [](const QString &message) { qInfo() << message; });
    connect(&controller, &Controller::playbackChanged, this, [&] { qInfo() << controller.playbackStatus(); });
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"bridge", QVariant::fromValue(&controller)}});
    engine.load(QUrl("qrc:/ui/Main.qml"));
    QCOMPARE(engine.rootObjects().size(), 1);
    auto *root = engine.rootObjects().first();
    auto *apply = root->findChild<QObject *>("apply");
    auto *setup = root->findChild<QObject *>("setup");
    QVERIFY(apply && setup);
    controller.refresh();
    QTRY_VERIFY(!controller.busy());
    root->setProperty("selectedScreen", target.name);
    QCOMPARE(root->property("displayName").toString(), target.name);
    QVERIFY(!controller.desktopEnabled());
    QCOMPARE(controller.scenePreview(), !library.isEmpty());
    QStringList projects{film};
    if (!library.isEmpty()) {
        const auto beach = library + "/steamapps/common/wallpaper_engine/projects/defaultprojects/beach";
        if (secondary)
            projects.append(beach);
        else
            projects.prepend(beach);
    }
    for (const auto &project : projects) {
        root->setProperty("selectedFolder", project);
        QTRY_VERIFY2(apply->property("enabled").toBool(), qPrintable(root->property("reason").toString()));
        QVERIFY(QMetaObject::invokeMethod(apply, "click"));
        if (project == projects.first()) {
            QTRY_VERIFY(setup->property("visible").toBool());
            QVERIFY(QMetaObject::invokeMethod(setup, "accept"));
        }
        QVERIFY(controller.desktopEnabled());
        QVERIFY(controller.applying());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.applying(), 27000);
        const auto state = current(target);
        qInfo() << "Checking frames and fullscreen on" << target.name;
        QCOMPARE(state["wallpaperPlugin"], Desktop::pluginId);
        const auto options = QJsonDocument::fromJson(state["Project"].toByteArray()).object();
        QCOMPARE(QFileInfo(QUrl(options["source"].toString()).toLocalFile()).absolutePath(), project);
        QVERIFY(state["Playback"].toString().endsWith("|playing"));
        QCOMPARE(current(other)["wallpaperPlugin"], unchanged["wallpaperPlugin"]);
        QCOMPARE(current(other)["Image"], unchanged["Image"]);
        QImage first;
        for (int i = 0; i < 2; ++i) {
            QTest::qWait(1100);
            const auto file = home + "/frame" + QString::number(i) + ".png";
            QFile::remove(file);
            QDBusReply<bool> grab = shell.call("grabContainmentImage", target.name, 640, 360, file);
            QVERIFY2(grab.value(), qPrintable(grab.error().message()));
            QTRY_VERIFY(!QImage(file).isNull());
            QImage frame(file);
            QVERIFY(!frame.isNull());
            if (i)
                QVERIFY(frame != first);
            first = frame;
        }
        QQuickWindow cover;
        cover.setTitle("Fullscreen test");
        cover.setScreen(qGuiApp->screens().first());
        cover.showFullScreen();
        QTRY_VERIFY(cover.isExposed());
        QCOMPARE(cover.screen()->name(), displays.first().name);
        if (secondary) {
            QTest::qWait(500);
            QVERIFY(current(target)["Playback"].toString().endsWith("|playing"));
        } else {
            QTRY_VERIFY(current(target)["Playback"].toString().endsWith("|paused"));
        }
        cover.hide();
        QTRY_VERIFY(current(target)["Playback"].toString().endsWith("|playing"));
    }
    // A readable file with invalid video data must not get a success status
    // left over from the previous request or lose the original restore point.
    root->setProperty("selectedFolder", broken);
    QVERIFY(QMetaObject::invokeMethod(apply, "click"));
    QVERIFY(controller.applying());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.applying(), 12000);
    QVERIFY(current(target)["Playback"].toString().endsWith("|error"));
    QVERIFY(controller.playbackStatus().contains("failed", Qt::CaseInsensitive));
    QVERIFY(controller.restorable().contains(target.name));
    QVERIFY(QMetaObject::invokeMethod(root->findChild<QObject *>("restore"), "click"));
    QCOMPARE(current(target)["wallpaperPlugin"], before["wallpaperPlugin"]);
    QCOMPARE(current(target)["Image"], before["Image"]);
    QCOMPARE(current(other)["wallpaperPlugin"], unchanged["wallpaperPlugin"]);
    QCOMPARE(current(other)["Image"], unchanged["Image"]);
    QVERIFY(!controller.restorable().contains(target.name));
}

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName("BridgeTest");
    QQuickStyle::setStyle("Basic");
    PlasmaTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "plasma-smoke.moc"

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
#ifdef BRIDGE_POINTER_TEST
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/fakeinput.h>
#include <KWayland/Client/registry.h>
#endif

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
    const auto web = qEnvironmentVariable("TEST_WEB");
    QStringList folders{film, broken, web};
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
    auto *mute = root->findChild<QObject *>("mute");
    auto *volume = root->findChild<QObject *>("volume");
    QVERIFY(apply && setup && mute && volume);
    QVERIFY(mute->property("checked").toBool());
    QVERIFY(volume->setProperty("value", 38));
    controller.refresh();
    QTRY_VERIFY(!controller.busy());
    root->setProperty("selectedScreen", target.name);
    QCOMPARE(root->property("displayName").toString(), target.name);
    QVERIFY(!controller.desktopEnabled());
    QCOMPARE(controller.scenePreview(), !library.isEmpty());
    QStringList projects = secondary ? QStringList{web, film} : QStringList{film, web};
    if (!library.isEmpty()) {
        const auto beach = library + "/steamapps/common/wallpaper_engine/projects/defaultprojects/beach";
        if (secondary)
            projects.append(beach);
        else
            projects.prepend(beach);
    }
    for (const auto &project : projects) {
        root->setProperty("selectedFolder", project);
        // Only unmute the generated silent clip, never a user's test scene.
        QVERIFY(mute->setProperty("checked", project != film));
        QVERIFY(root->findChild<QObject *>("playbackNotice")->property("text").toString().isEmpty());
        QTRY_VERIFY2(apply->property("enabled").toBool(), qPrintable(root->property("reason").toString()));
        QVERIFY(QMetaObject::invokeMethod(apply, "click"));
        if (!Desktop::installed(project == web)) {
            QTRY_VERIFY(setup->property("visible").toBool());
            QVERIFY(QMetaObject::invokeMethod(setup, "accept"));
        }
        QVERIFY(Desktop::installed(project == web));
        QVERIFY(controller.applying());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.applying(), 27000);
        const auto state = current(target);
        qInfo() << "Checking frames and fullscreen on" << target.name;
        QCOMPARE(state["wallpaperPlugin"], project == web ? Desktop::webPluginId : Desktop::pluginId);
        const auto options = QJsonDocument::fromJson(state["Project"].toByteArray()).object();
        QCOMPARE(options["muted"].toBool(), project != film);
        QCOMPARE(options["volume"].toInt(), 38);
        const auto source = QUrl(options["source"].toString()).toLocalFile();
        if (project == web) {
            QCOMPARE(options["type"].toString(), "web");
            QVERIFY(source.startsWith(home + "/.local/share/wallpaper-bridge/web/"));
        } else {
            QCOMPARE(QFileInfo(source).absolutePath(), project);
        }
        QVERIFY(state["Playback"].toString().endsWith("|playing"));
        QCOMPARE(current(other)["wallpaperPlugin"], unchanged["wallpaperPlugin"]);
        QCOMPARE(current(other)["Image"], unchanged["Image"]);
#ifdef BRIDGE_POINTER_TEST
        // All session and output checks above must succeed before creating
        // any input device. Only drive the built-in synthetic page.
        KWayland::Client::Registry registry;
        KWayland::Client::FakeInput *pointer = nullptr;
        if (project == web && web == home + "/web") {
            using namespace KWayland::Client;
            auto connection = ConnectionThread::fromApplication(&registry);
            QVERIFY(connection);
            registry.create(connection);
            registry.setup();
            QTRY_VERIFY(registry.hasInterface(Registry::Interface::FakeInput));
            const auto seat = registry.interface(Registry::Interface::FakeInput);
            pointer = registry.createFakeInput(seat.name, seat.version, &registry);
            QVERIFY(pointer && pointer->isValid());
            pointer->authenticate("Bridge Plasma test",
                                  "Check mouse tracking in the temporary Wayland session");
            qobject_cast<QQuickWindow *>(root)->hide();
            QTest::qWait(250);
        }
#endif
        QImage first;
        for (int i = 0; i < 2; ++i) {
#ifdef BRIDGE_POINTER_TEST
            if (pointer) {
                const auto screen = qGuiApp->screens().at(secondary ? 1 : 0)->geometry();
                pointer->requestPointerMoveAbsolute(
                    screen.topLeft() + QPoint((i ? 3 : 1) * screen.width() / 4, screen.height() / 2));
            }
#endif
            QTest::qWait(1100);
            const auto file = home + (project == web ? "/web-frame" : "/frame") + QString::number(i) + ".png";
            QFile::remove(file);
            QDBusReply<bool> grab = shell.call("grabContainmentImage", target.name, 640, 360, file);
            QVERIFY2(grab.value(), qPrintable(grab.error().message()));
            QTRY_VERIFY(!QImage(file).isNull());
            QImage frame(file);
            QVERIFY(!frame.isNull());
#ifdef BRIDGE_POINTER_TEST
            if (pointer) {
                const auto color = frame.pixelColor(frame.width() / 2, frame.height() / 2);
                QVERIFY2(i ? (color.red() > 230 && color.green() < 25)
                           : (color.green() > 230 && color.red() < 25),
                         qPrintable(color.name()));
            }
#endif
            if (i)
                QVERIFY(frame != first);
            first = frame;
        }
#ifdef BRIDGE_POINTER_TEST
        if (pointer) {
            // KWayland binds v4 here. The protocol's destroy request needs v5,
            // so drop the local proxy without sending that request.
            pointer->destroy();
            qobject_cast<QQuickWindow *>(root)->show();
        }
#endif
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
    // Switching the project must not leave the previous wallpaper's
    // success message visible, even before pressing Apply.
    root->setProperty("selectedFolder", broken);
    QVERIFY(root->findChild<QObject *>("playbackNotice")->property("text").toString().isEmpty());
    // A readable file with invalid video data must not get a success status
    // left over from the previous request or lose the original restore point.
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

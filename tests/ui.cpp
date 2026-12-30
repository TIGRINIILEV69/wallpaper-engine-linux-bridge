// SPDX-License-Identifier: GPL-2.0-or-later
#include "controller.h"

#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QTest>

class UiTest : public QObject {
    Q_OBJECT
  private slots:
    void browseAndFilter();
};

void UiTest::browseAndFilter() {
    const auto folder = QDir::homePath() + "/test-projects";
    for (const QString &title : QStringList{"Sea", "Mountain"}) {
        const auto directory = folder + "/" + title;
        QVERIFY(QDir().mkpath(directory));
        QFile file(directory + "/project.json");
        QVERIFY(file.open(QFile::WriteOnly));
        file.write(R"({"type":"video","file":"loop.mp4"})");
        QFile media(directory + "/loop.mp4");
        QVERIFY(media.open(QFile::WriteOnly));
    }
    Controller controller;
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"bridge", QVariant::fromValue(&controller)}});
    engine.load(QUrl("qrc:/ui/Main.qml"));
    QCOMPARE(engine.rootObjects().size(), 1);
    auto *root = engine.rootObjects().first();
    auto *library = root->findChild<QObject *>("library");
    auto *search = root->findChild<QObject *>("search");
    auto *apply = root->findChild<QObject *>("apply");
    auto *folders = root->findChild<QObject *>("folders");
    QVERIFY(library && search && apply && folders);
    controller.addFolder(QUrl::fromLocalFile(folder));
    QTRY_VERIFY(!controller.busy());
    QTRY_COMPARE(library->property("count").toInt(), 2);
    QVERIFY(!apply->property("enabled").toBool());
    search->setProperty("text", "moUN");
    QTRY_COMPARE(library->property("count").toInt(), 1);
    search->setProperty("text", "snow");
    QTRY_COMPARE(library->property("count").toInt(), 0);
    search->setProperty("text", "");
    root->setProperty("origin", "Workshop");
    QTRY_COMPARE(library->property("count").toInt(), 0);
    root->setProperty("origin", "Local");
    QTRY_COMPARE(library->property("count").toInt(), 2);
    QVERIFY(QMetaObject::invokeMethod(folders, "open"));
    QTRY_VERIFY(folders->property("visible").toBool());
    controller.removeFolder(folder);
    QTRY_COMPARE(library->property("count").toInt(), 0);
    QVERIFY(QFileInfo::exists(folder + "/Sea/project.json"));
}

int main(int argc, char **argv) {
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app.setOrganizationName("BridgeTest");
    QQuickStyle::setStyle("Basic");
    UiTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "ui.moc"

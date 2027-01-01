// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktop.h"
#include "plasma.h"
#include "web.h"
#include <QJsonObject>

#include <QDir>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

class BridgeTests : public QObject {
    Q_OBJECT
    QTemporaryDir tmp;

    static void put(const QString &path, const QByteArray &data = {}) {
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(data), data.size());
    }

  private slots:
    void steamLibraries();
    void legacyAndLocal();
    void rejectInvalidPaths();
    void localWeb();
    void rendererMapping();
    void desktopSetup();
};

void BridgeTests::steamLibraries() {
    const auto home = tmp.path() + "/home";
    const auto root = home + "/.local/share/Steam";
    const auto extra = tmp.path() + "/Game Library";
    const auto ignored = tmp.path() + "/ignored";
    const auto flatpak = home + "/.var/app/com.valvesoftware.Steam/.local/share/Steam";
    const auto install = extra + "/steamapps/common/wallpaper_engine";
    QVERIFY(QDir().mkpath(install + "/assets"));
    QVERIFY(QDir().mkpath(ignored + "/steamapps"));
    QVERIFY(QDir().mkpath(flatpak + "/steamapps"));
    put(root + "/steamapps/libraryfolders.vdf", QString(R"("libraryfolders" { // Steam comment
                "0" { "path" "%1" "label" "%3" "apps" { "431960" "320" } }
                "1" { "path" "%2" }
                "2" { "path" "/absent" }
            })")
                                                    .arg(root, extra, ignored)
                                                    .toUtf8());
    const auto workshop = root + "/steamapps/workshop/content/431960/123";
    put(workshop + "/project.json",
        R"({"type":"Scene","title":"Ferns","file":"scene.json","preview":"preview.gif"})");
    put(workshop + "/scene.pkg");
    put(workshop + "/preview.gif");
    const auto builtin = install + "/projects/defaultprojects/example";
    put(builtin + "/project.json", R"({"file":"other.json","title":"Autumn"})");
    put(builtin + "/other.json");
    put(root + "/steamapps/workshop/content/555/7/project.json", R"({"file":"other.json"})");
    put(install + "/projects/myprojects/broken/project.json", "{");
    auto cat = discover(steamRoots(home), {root, workshop, extra + "/steamapps"});
    QCOMPARE(cat.engine, extra);
    QCOMPARE(cat.libraries, QStringList({root, extra, flatpak}));
    QCOMPARE(cat.projects.size(), 2);
    QCOMPARE(cat.warnings.size(), 1);
    QCOMPARE(cat.projects.at(0).type, "scene");
    QCOMPARE(cat.projects.at(0).title, "Autumn");
    QCOMPARE(cat.projects.at(1).origin, "Workshop");
    QCOMPARE(cat.projects.at(1).library, extra);
    QCOMPARE(cat.projects.at(1).source, workshop + "/scene.json");
    QVERIFY(cat.projects.at(1).problem.isEmpty());
}

void BridgeTests::legacyAndLocal() {
    const auto root = tmp.path() + "/legacy";
    const auto library = tmp.path() + "/other";
    const auto video = library + "/steamapps/common/wallpaper_engine/projects/myprojects/clip";
    put(root + "/steamapps/libraryfolders.vdf",
        QString(R"("LibraryFolders" { "1" "%1" })").arg(library).toUtf8());
    put(video + "/project.json", R"({"type":"Video","file":"clips\\sun #2.mp4"})");
    put(video + "/clips/sun #2.mp4");
    auto cat = discover({root});
    QCOMPARE(cat.projects.size(), 1);
    auto p = cat.projects.first();
    QCOMPARE(p.title, "clip");
    QCOMPARE(p.type, "video");
    QCOMPARE(p.origin, "Local");
    QVERIFY(p.problem.isEmpty());
    QCOMPARE(QUrl(p.details()["source"].toString()).toLocalFile(), video + "/clips/sun #2.mp4");
    QCOMPARE(discover({}, {video}).projects.size(), 1);
}

void BridgeTests::rejectInvalidPaths() {
    const auto folder = tmp.path() + "/unsafe";
    put(tmp.path() + "/outside.mp4");
    QVERIFY(QDir().mkpath(folder));
    QVERIFY(QFile::link(tmp.path() + "/outside.mp4", folder + "/linked.mp4"));
    for (const auto &name : QStringList{"../outside.mp4", tmp.path() + "/outside.mp4", "linked.mp4",
                                        "https://example.com/film.mp4", "bad.exe", "missing.mp4"}) {
        put(folder + "/project.json",
            QJsonDocument::fromVariant(
                QVariantMap{{"type", "video"}, {"file", name}, {"preview", "../outside.jpg"}})
                .toJson());
        const auto p = readProject(folder, "Local", {});
        QVERIFY(!p.problem.isEmpty());
        QVERIFY(p.preview.isEmpty());
        QVERIFY(p.source.isEmpty());
    }
    put(folder + "/project.json", R"({"file":"../scene.json","type":"scene"})");
    put(folder + "/scene.pkg");
    QVERIFY(readProject(folder, "Workshop", tmp.path()).source.isEmpty());
    put(folder + "/project.json", R"({"type":"application","file":"bad.exe"})");
    QVERIFY(!readProject(folder, "Local", {}).problem.isEmpty());
}

void BridgeTests::localWeb() {
    const auto folder = tmp.path() + "/web page";
    const auto output = tmp.path() + "/snapshots";
    const auto entry = folder + "/index.html";
    const QByteArray html = R"(<body title="a&b"><script>const text = "</iframe>";</script></body>)";
    put(entry, html);
    put(folder + "/project.json", R"({"type":"web","file":"index.html"})");
    const auto project = readProject(folder, "Workshop", {});
    QVERIFY(project.playable());
    QCOMPARE(project.source, entry);
    const auto snapshot = Web::snapshot(project.source, output);
    QVERIFY(snapshot.startsWith(output + "/"));
    QFile cached(snapshot);
    QVERIFY(cached.open(QFile::ReadOnly));
    const auto data = cached.readAll();
    QVERIFY(data.contains("default-src 'none'"));
    QVERIFY(data.contains("sandbox=\"allow-scripts\""));
    QVERIFY(data.contains("&quot;a&amp;b&quot;"));
    QVERIFY(!data.contains("allow-same-origin"));
    QCOMPARE(Web::snapshot(entry, output), snapshot);
    QFile original(entry);
    QVERIFY(original.open(QFile::ReadOnly));
    QCOMPARE(original.readAll(), html);
    put(tmp.path() + "/outside.html", html);
    QVERIFY(QFile::link(tmp.path() + "/outside.html", folder + "/link.html"));
    for (const auto &name :
         {"../outside.html", "link.html", "https://example.com/index.html", "missing.html"}) {
        put(folder + "/project.json", QJsonDocument(QJsonObject{{"type", "web"}, {"file", name}}).toJson());
        QVERIFY(!readProject(folder, "Local", {}).playable());
    }
    put(entry);
    QVERIFY(Web::snapshot(entry, output).isEmpty());
    QVERIFY(QFile::resize(entry, Web::maxSize + 1));
    put(folder + "/project.json", R"({"type":"web","file":"index.html"})");
    QVERIFY(!readProject(folder, "Local", {}).playable());
}

void BridgeTests::rendererMapping() {
    Project p;
    p.folder = "/folder/421";
    p.source = p.folder + "/a #1+2.json";
    p.preview = p.folder + "/cover #1.jpg";
    p.type = "scene";
    p.library = "/Media Drive";
    const auto config = Plasma::parameters(p, {2, 24, false, true, true, 37}, "request");
    const auto data = QJsonDocument::fromJson(config["Project"].toByteArray()).object();
    QCOMPARE(data["source"].toString(), "file:///folder/421/a%20%231+2.json");
    QCOMPARE(data["preview"].toString(), "file:///folder/421/cover%20%231.jpg");
    QCOMPARE(data["assets"].toString(), "file:///Media%20Drive/steamapps/common/wallpaper_engine/assets");
    QCOMPARE(data["request"].toString(), "request");
    QCOMPARE(data["fps"].toInt(), 24);
    QCOMPARE(data["volume"].toInt(), 37);
    QVERIFY(data["muted"].toBool());
    QVERIFY(!data["pauseFullscreen"].toBool(true));
    QCOMPARE(data["mode"].toInt(), 2);
    QVERIFY(data["reactive"].toBool());
    Plasma::Request request;
    p.type = "application";
    QVERIFY(!Plasma::apply("", p, {}, request).isEmpty());
}

void BridgeTests::desktopSetup() {
    QVERIFY(tmp.isValid());
    const auto data = tmp.path() + "/data";
    qputenv("XDG_DATA_HOME", data.toUtf8());
    qunsetenv("WALLPAPER_BRIDGE_MODULES");
    const auto path = Desktop::packagePath();
    QVERIFY(path.startsWith(data + "/"));
    QVERIFY(!Desktop::installed());
    put(path + "/personal-file", "keep");
    QVERIFY(!Desktop::install().isEmpty());
    QVERIFY(QFileInfo::exists(path + "/personal-file"));
    QVERIFY(QDir().rename(path, data + "/personal"));
    QVERIFY(QFile::link(data + "/personal", path));
    QVERIFY(!Desktop::install().isEmpty());
    QVERIFY(QFile::remove(path));
    QCOMPARE(Desktop::install(), QString());
    QVERIFY(Desktop::installed());
    QVERIFY(QFileInfo::exists(path + "/LICENSE"));
    QVERIFY(QFileInfo::exists(path + "/contents/ui/StartupCover.qml"));
    QVERIFY(QFileInfo::exists(path + "/THIRD_PARTY_LICENSES.md"));
    QCOMPARE(Desktop::install(), QString());
    QVERIFY(QFile::remove(path + "/contents/config/main.xml"));
    QVERIFY(!Desktop::installed());
    QCOMPARE(Desktop::install(), QString());
    const auto modules = tmp.path() + "/modules";
    qputenv("WALLPAPER_BRIDGE_MODULES", modules.toUtf8());
    put(modules + "/BridgeScene/qmldir", "module BridgeScene");
    put(modules + "/BridgeScene/libBridgeScene.so", "dummy");
    put(modules + "/BridgeScene/NOTICES.txt", "test notices");
    QVERIFY(!Desktop::installed());
    QCOMPARE(Desktop::install(), QString());
    QVERIFY(Desktop::installed());
    put(modules + "/BridgeScene/libBridgeScene.so", "other");
    QVERIFY(!Desktop::installed());
    QCOMPARE(Desktop::install(), QString());
    qunsetenv("WALLPAPER_BRIDGE_MODULES");
    QCOMPARE(Desktop::localModules(), path + "/contents/ui");
    QVERIFY(Desktop::installed());
    QVERIFY(QFileInfo::exists(path + "/contents/ui/BridgeScene/NOTICES.txt"));
    QVERIFY(Desktop::owns(Desktop::legacyWebPluginId));
    QVERIFY(Desktop::owns(Desktop::webPluginId));
    QVERIFY(!Desktop::owns("org.kde.image"));
    QVERIFY(!Desktop::installed(true));
    QCOMPARE(Desktop::install(true), QString());
    QVERIFY(Desktop::installed(true));
    QVERIFY(Desktop::installed());
    QVERIFY(QFileInfo::exists(Desktop::packagePath(true) + "/contents/ui/WebPlayer.qml"));
    QVERIFY(!QFileInfo::exists(Desktop::packagePath(true) + "/contents/ui/BridgeScene"));
    QVERIFY(!QFileInfo::exists(path + "/contents/ui/WebPlayer.qml"));
}

QTEST_GUILESS_MAIN(BridgeTests)
#include "tests.moc"

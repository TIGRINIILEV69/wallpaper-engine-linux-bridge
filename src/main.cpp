// SPDX-License-Identifier: GPL-2.0-or-later
#include "controller.h"
#include "desktop.h"
#include "web.h"
#include <QTemporaryDir>

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QTextStream>
#include <memory>

int main(int argc, char **argv) {
    // Listing the library also works from a headless terminal.
    for (int i = 1; i < argc; ++i)
        if (QByteArrayView(argv[i]) == "--scan")
            qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app.setOrganizationName("WallpaperBridge");
    app.setApplicationName("wallpaper-bridge");
    app.setApplicationDisplayName("Wallpaper Bridge");
    app.setApplicationVersion(BRIDGE_VERSION);
    app.setDesktopFileName("io.github.wallpaperbridge.Bridge");
    app.setWindowIcon(QIcon(":/assets/icon.svg"));
    QIcon::setFallbackThemeName("breeze");
    QQuickStyle::setStyle("Basic");

    QCommandLineParser parser;
    parser.setApplicationDescription("Browse installed Steam Wallpaper Engine projects.");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({"scan", "Print library information as JSON and exit."});
    parser.addOption({"library", "Also scan a Steam library or project folder.", "directory"});
    parser.addOption({"preview", "Preview a trusted video, web or scene project.", "directory"});
    parser.addOption({"unmute", "Enable the wallpaper's own sound in the preview."});
    parser.addOption({"volume", "Preview volume from 0 to 100 percent.", "percent", "100"});
    parser.process(app);
    const auto roots = steamRoots(QDir::homePath());
    const auto extras = QSettings().value("folders").toStringList() + parser.values("library");
    if (parser.isSet("scan")) {
        const auto catalog = discover(roots, extras);
        const QVariantMap data{{"libraries", catalog.libraries},
                               {"engine", catalog.engine},
                               {"projects", catalog.items()},
                               {"warnings", catalog.warnings}};
        QTextStream(stdout) << QJsonDocument::fromVariant(data).toJson();
        return 0;
    }
    std::unique_ptr<Controller> controller;
    std::unique_ptr<QTemporaryDir> previewDir;
    QQmlApplicationEngine engine;
    if (parser.isSet("preview")) {
        // The parent already resolved the asset library. Avoid rescanning every
        // subscription for a second time when opening a preview.
        QString library = parser.value("library");
        if (!QDir(library + "/steamapps/common/wallpaper_engine/assets").exists())
            library = discover(roots, extras).engine;
        const auto project = readProject(parser.value("preview"), "Local", library);
        if (!project.playable()) {
            qWarning() << "Cannot preview this project." << project.problem;
            return 1;
        }
        bool validVolume;
        const int volume = parser.value("volume").toInt(&validVolume);
        if (!validVolume || volume < 0 || volume > 100)
            parser.showHelp(1);
        auto item = project.details();
        item["volume"] = volume;
        item["muted"] = !parser.isSet("unmute");
        if (project.type == "web") {
            previewDir = std::make_unique<QTemporaryDir>();
            const auto page = Web::snapshot(project.source, previewDir->path());
            if (page.isEmpty())
                return 1;
            item["source"] = QUrl::fromLocalFile(page).toString(QUrl::FullyEncoded);
        }
        if (project.type == "scene") {
            const auto modules = Desktop::localModules();
            if (modules.isEmpty()) {
                qWarning()
                    << "Scene support is missing. Build the optional module with tools/build-renderer.sh.";
                return 1;
            }
            engine.addImportPath(modules);
        }
        item["assets"] = QUrl::fromLocalFile(project.library + "/steamapps/common/wallpaper_engine/assets");
        engine.setInitialProperties({{"project", item}});
        engine.load(QUrl("qrc:/ui/Preview.qml"));
    } else {
        controller = std::make_unique<Controller>(parser.values("library"));
        engine.setInitialProperties({{"bridge", QVariant::fromValue(controller.get())}});
        engine.load(QUrl("qrc:/ui/Main.qml"));
        controller->refresh();
    }
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}

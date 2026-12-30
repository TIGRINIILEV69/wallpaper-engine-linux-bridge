// SPDX-License-Identifier: GPL-2.0-or-later
#include "catalog.h"
#include "web.h"

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>

namespace {
QString localUrl(const QString &file) {
    return file.isEmpty() ? QString() : QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded);
}

// Project metadata comes from the Workshop. Only accept files within that project,
// including after resolving symlinks. Packed scenes name a virtual JSON entry.
QString member(const QString &folder, QString name, const QStringList &extensions, bool packed = false) {
    name.replace('\\', '/');
    if (name.isEmpty() || !QDir::isRelativePath(name) || name.contains(QChar::Null) || name.contains(':') ||
        name.split('/').contains(".."))
        return {};
    const QFileInfo file(QDir(folder), name);
    if (!extensions.contains(file.suffix().toLower()))
        return {};
    if (packed && !file.exists() && !file.isSymLink() && !name.contains('/'))
        return file.absoluteFilePath();
    if (!file.isFile() || !file.isReadable() || !file.canonicalFilePath().startsWith(folder + '/'))
        return {};
    return file.absoluteFilePath();
}

QStringList libraryFolders(const QString &root) {
    QStringList paths{root};
    QFile file(root + "/steamapps/libraryfolders.vdf");
    if (!file.open(QFile::ReadOnly)) {
        file.setFileName(root + "/config/libraryfolders.vdf");
        if (!file.open(QFile::ReadOnly))
            return paths;
    }

    // Accept both the older numbered strings and current numbered objects.
    // Track depth so app IDs, labels and sizes never become library paths.
    static const QRegularExpression token(R"vdf(//[^\n]*|"((?:\\.|[^"\\])*)"|[{}])vdf");
    auto tokens = token.globalMatch(QString::fromUtf8(file.read(8 * 1024 * 1024)));
    int depth = 0;
    QString key;
    while (tokens.hasNext()) {
        const auto match = tokens.next();
        if (match.captured().startsWith("//"))
            continue;
        if (match.captured() == "{" || match.captured() == "}") {
            depth += match.captured() == "{" ? 1 : -1;
            key.clear();
        } else if (key.isNull()) {
            key = match.captured(1);
        } else {
            bool numbered = false;
            key.toUInt(&numbered);
            if ((depth == 1 && numbered) || (depth == 2 && key.compare("path", Qt::CaseInsensitive) == 0)) {
                QString path = match.captured(1);
                path.replace("\\\\", "\\").replace("\\\"", "\"");
                if (path.startsWith('/'))
                    paths.append(path);
            }
            key.clear();
        }
    }
    return paths;
}
} // namespace

QStringList steamRoots(const QString &home) {
    return {home + "/.local/share/Steam", home + "/.steam/steam", home + "/.steam/root",
            home + "/.steam/debian-installation",
            home + "/.var/app/com.valvesoftware.Steam/.local/share/Steam"};
}

Project readProject(const QString &folder, const QString &origin, const QString &library) {
    Project p;
    p.folder = QFileInfo(folder).canonicalFilePath();
    p.origin = origin;
    p.library = library;
    if (p.folder.isEmpty())
        return {};
    QFile file(member(p.folder, "project.json", {"json"}));
    if (file.fileName().isEmpty() || !file.open(QFile::ReadOnly) || file.size() > 8 * 1024 * 1024)
        return {};
    const auto json = QJsonDocument::fromJson(file.readAll()).object();
    if (json.isEmpty())
        return {};
    p.title = json.value("title").toString().simplified().left(200);
    if (p.title.isEmpty())
        p.title = QFileInfo(folder).fileName();
    p.preview = member(p.folder, json.value("preview").toString(), {"jpg", "jpeg", "png", "gif", "webp"});
    const QString name = json.value("file").toString();
    const QString suffix = QFileInfo(name).suffix().toLower();
    const QStringList videos{"mp4", "webm", "mkv", "avi", "mov", "m4v", "wmv"};
    p.type = json.value("type").toString().toLower();
    if (p.type.isEmpty()) {
        if (suffix == "json")
            p.type = "scene";
        else if (videos.contains(suffix))
            p.type = "video";
        else if (suffix == "html" || suffix == "htm")
            p.type = "web";
        else
            p.type = "unknown";
    }
    if (p.type == "video")
        p.source = member(p.folder, name, videos);
    else if (p.type == "web") {
        p.source = member(p.folder, name, {"html", "htm"});
        if (!p.source.isEmpty() && QFileInfo(p.source).size() > Web::maxSize)
            p.problem = "This web page exceeds the 32 MiB limit.";
    } else if (p.type == "scene") {
        const bool packed = !member(p.folder, "scene.pkg", {"pkg"}).isEmpty();
        p.source = member(p.folder, name, {"json"}, packed);
    } else {
        p.problem = "Unsupported project type. Windows applications and presets cannot run here.";
    }
    if (p.problem.isEmpty() && p.source.isEmpty())
        p.problem = "The project file is missing, outside its folder, or has an unsupported format.";
    if (p.type == "scene" && p.problem.isEmpty() && library.isEmpty())
        p.problem = "Install Wallpaper Engine in Steam or add its Steam library to load scene assets.";
    return p;
}

QVariantMap Project::details() const {
    return {{"folder", folder},
            {"title", title},
            {"type", type},
            {"origin", origin},
            {"source", localUrl(source)},
            {"preview", localUrl(preview)},
            {"problem", problem}};
}

QVariantList Catalog::items() const {
    QVariantList items;
    for (const auto &project : projects)
        items.append(project.details());
    return items;
}

Catalog discover(const QStringList &roots, const QStringList &extras) {
    Catalog result;
    QStringList manual;
    for (const QString &input : roots + extras) {
        const QFileInfo info(input);
        if (!info.isDir()) {
            if (extras.contains(input))
                result.warnings.append("Folder unavailable: " + input);
            continue;
        }
        QString base = info.canonicalFilePath();
        if (info.fileName() == "steamapps")
            base = info.absolutePath();
        if (!QDir(base + "/steamapps").exists()) {
            if (extras.contains(input))
                manual.append(base);
            continue;
        }
        for (const QString &path : libraryFolders(base)) {
            const QString lib = QFileInfo(path).canonicalFilePath();
            if (lib.isEmpty() || !QDir(lib + "/steamapps").exists() || result.libraries.contains(lib))
                continue;
            result.libraries.append(lib);
            if (QDir(lib + "/steamapps/common/wallpaper_engine/assets").exists())
                result.engine = lib;
        }
    }

    QSet<QString> seen;
    auto scan = [&](const QString &root, const QString &origin, const QString &engine) {
        const QDir dir(root);
        if (!dir.exists())
            return;
        QStringList entries;
        if (dir.exists("project.json"))
            entries.append(".");
        else
            entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
        for (const auto &name : entries) {
            const QString folder = QFileInfo(dir.filePath(name)).canonicalFilePath();
            if (folder.isEmpty() || seen.contains(folder) || !QFileInfo::exists(folder + "/project.json"))
                continue;
            seen.insert(folder);
            auto project = readProject(folder, origin, engine);
            if (project.folder.isEmpty())
                result.warnings.append("Could not read " + folder + "/project.json");
            else
                result.projects.append(project);
        }
    };

    for (const QString &lib : std::as_const(result.libraries)) {
        const QString apps = lib + "/steamapps";
        const QString engine = QDir(apps + "/common/wallpaper_engine/assets").exists() ? lib : result.engine;
        scan(apps + "/workshop/content/431960", "Workshop", engine);
        scan(apps + "/common/wallpaper_engine/projects/defaultprojects", "Built-in", engine);
        scan(apps + "/common/wallpaper_engine/projects/myprojects", "Local", engine);
        scan(apps + "/common/wallpaper_engine/projects/backup", "Local", engine);
    }
    for (const QString &root : manual) {
        const auto count = seen.size();
        scan(root, "Local", result.engine);
        if (seen.size() == count && !seen.contains(root))
            result.warnings.append("No new projects in " + root);
    }
    std::sort(result.projects.begin(), result.projects.end(), [](const Project &a, const Project &b) {
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    });
    return result;
}

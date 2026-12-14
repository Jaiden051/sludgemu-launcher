#include "title_config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QXmlStreamReader>

static QString existing_file(const QDir& dir, const QString& name) {
    return !name.isEmpty() && QFileInfo(dir.filePath(name)).isFile() ? dir.filePath(name) : QString();
}

// A reference into the package's resources.pri, not the text itself.
static bool is_resource(const QString& text) {
    return text.startsWith("ms-resource:");
}

TitleConfig title_config_read(const QString& path) {
    TitleConfig t;
    QFileInfo picked(path);
    const bool is_config = picked.fileName().compare("MicrosoftGame.Config", Qt::CaseInsensitive) == 0;
    const bool is_exe = picked.isFile() && !is_config;
    t.folder = picked.isFile() || is_config ? picked.absolutePath() : picked.absoluteFilePath();
    t.path = is_exe ? picked.absoluteFilePath() : t.folder;

    const QDir dir(t.folder);
    QString exe, display, title_name;
    QFile file(dir.filePath("MicrosoftGame.Config"));
    if (file.open(QIODevice::ReadOnly)) {
        // A malformed file ends the loop: what came before it still counts, as it does for sludgemu.
        for (QXmlStreamReader xml(&file); !xml.atEnd();) {
            if (xml.readNext() != QXmlStreamReader::StartElement)
                continue;
            const auto attributes = xml.attributes();
            if (xml.name() == u"Executable" && exe.isEmpty()) { // sludgemu runs the first one
                exe = attributes.value("Name").toString();
                display = attributes.value("OverrideDisplayName").toString();
            } else if (xml.name() == u"ShellVisuals") {
                title_name = attributes.value("DefaultDisplayName").toString();
                t.publisher = attributes.value("PublisherDisplayName").toString();
                if (is_resource(t.publisher))
                    t.publisher.clear();
                t.splash = existing_file(dir, attributes.value("SplashScreenImage").toString());
            } else if (xml.name() == u"Identity") {
                t.version = attributes.value("Version").toString();
            } else if (xml.name() == u"TitleId") {
                t.title_id = xml.readElementText().trimmed();
            } else if (xml.name() == u"StoreId") {
                t.store_id = xml.readElementText().trimmed();
            }
        }
    }

    for (const QString& name : {display, title_name, dir.dirName()}) {
        if (!name.isEmpty() && !is_resource(name)) {
            t.name = name;
            break;
        }
    }

    if (is_exe)
        t.executable = t.path;
    else if (!exe.isEmpty())
        t.executable = dir.filePath(exe);

    if (!picked.exists())
        t.problem = "Not found: " + QDir::toNativeSeparators(path);
    else if (!is_exe && exe.isEmpty())
        t.problem = "No MicrosoftGame.Config naming an executable in " + QDir::toNativeSeparators(t.folder);
    else if (!is_exe && existing_file(dir, exe).isEmpty())
        t.problem = "Executable not found: " + QDir::toNativeSeparators(dir.filePath(exe));
    return t;
}

#include "launcher.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <QUuid>

#include "config_file.h"
#include "title_config.h"

// Read from the title's folder at every start, so not saved.
static const QStringList k_derived_keys = {"version", "publisher", "storeId", "executable",
                                           "folder",  "splash",    "problem"};

static QString new_id() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

static QString local_url(const QString& path) {
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

static void add_derived(QJsonObject* game, const TitleConfig& title) {
    (*game)["version"] = title.version;
    (*game)["publisher"] = title.publisher;
    (*game)["storeId"] = title.store_id;
    (*game)["executable"] = QDir::toNativeSeparators(title.executable);
    (*game)["folder"] = QDir::toNativeSeparators(title.folder);
    (*game)["splash"] = local_url(title.splash);
    (*game)["problem"] = title.problem;
}

static int find_path(const JsonListModel& list, const char* key, const QString& path) {
    for (int i = 0; i < list.count(); i++) {
        if (list.at(i)[key].toString().compare(path, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}

// The current one as saved, or the first when that one is gone.
static QString valid_id(const JsonListModel& list, const QString& id) {
    return list.find(id) >= 0 ? id : list.at(0)["id"].toString();
}

Launcher::Launcher(QObject* parent)
    : QObject(parent), data_dir_(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)),
      games_(QStringList{"id", "name", "path", "titleId", "lastRun"} + k_derived_keys, this),
      builds_({"id", "name", "exe"}, this), profiles_({"id", "name"}, this) {
    connect(&runner_, &Runner::finished, this, &Launcher::on_finished);
    connect(this, &Launcher::current_changed, this, &Launcher::plan_changed);
    for (JsonListModel* list : {&games_, &builds_, &profiles_})
        connect(list, &JsonListModel::changed, this, &Launcher::plan_changed);
    const QString path = data_dir_ + "/config.json";
    if (!config_read(path, &config_, &load_error_)) {
        load_error_ = QString("%1 can't be read: %2.\nNothing is saved until it is fixed or removed.")
                          .arg(QDir::toNativeSeparators(path), load_error_);
        return;
    }
    for (const QJsonValue& value : config_["games"].toArray()) {
        QJsonObject game = value.toObject();
        add_derived(&game, title_config_read(game["path"].toString()));
        games_.append(game);
    }
    for (const QJsonValue& value : config_["builds"].toArray())
        builds_.append(value.toObject());
    for (const QJsonValue& value : config_["profiles"].toArray())
        profiles_.append(value.toObject());
    if (!profiles_.count())
        profiles_.append({{"id", new_id()}, {"name", "Default"}});
    const QJsonObject settings = config_["settings"].toObject();
    game_id_ = valid_id(games_, settings["gameId"].toString());
    build_id_ = valid_id(builds_, settings["buildId"].toString());
    profile_id_ = valid_id(profiles_, settings["profileId"].toString());
}

void Launcher::save() {
    if (!load_error_.isEmpty())
        return;
    QJsonArray games, builds, profiles;
    for (QJsonObject game : games_.rows()) {
        for (const QString& key : k_derived_keys)
            game.remove(key);
        games.append(game);
    }
    for (const QJsonObject& build : builds_.rows())
        builds.append(build);
    for (const QJsonObject& profile : profiles_.rows())
        profiles.append(profile);
    QJsonObject settings = config_["settings"].toObject();
    settings["gameId"] = game_id_;
    settings["buildId"] = build_id_;
    settings["profileId"] = profile_id_;
    config_["games"] = games;
    config_["builds"] = builds;
    config_["profiles"] = profiles;
    config_["settings"] = settings;
    QString error;
    if (!config_write(data_dir_ + "/config.json", config_, &error))
        emit failed("Settings could not be saved: " + error);
}

void Launcher::set_game_id(const QString& id) {
    if (running() || games_.find(id) < 0)
        return;
    game_id_ = id;
    emit current_changed();
    save();
}

void Launcher::set_build_id(const QString& id) {
    if (builds_.find(id) < 0)
        return;
    build_id_ = id;
    emit current_changed();
    save();
}

void Launcher::set_profile_id(const QString& id) {
    if (profiles_.find(id) < 0)
        return;
    profile_id_ = id;
    emit current_changed();
    save();
}

void Launcher::addGame(const QUrl& url) {
    const TitleConfig title = title_config_read(url.toLocalFile());
    if (!title.problem.isEmpty()) {
        emit failed(title.problem);
        return;
    }
    const QString path = QDir::toNativeSeparators(title.path);
    int row = find_path(games_, "path", path);
    if (row < 0) {
        row = games_.count();
        QJsonObject game{{"id", new_id()}, {"path", path}, {"titleId", title.title_id}, {"name", title.name}};
        add_derived(&game, title);
        games_.append(game);
        save();
    }
    set_game_id(games_.at(row)["id"].toString());
}

void Launcher::addBuild(const QUrl& url) {
    const QFileInfo exe(url.toLocalFile());
    const QString path = QDir::toNativeSeparators(exe.absoluteFilePath());
    if (!exe.isFile()) {
        emit failed("Not found: " + path);
        return;
    }
    int row = find_path(builds_, "exe", path);
    if (row < 0) {
        row = builds_.count();
        builds_.append({{"id", new_id()}, {"name", exe.dir().dirName()}, {"exe", path}});
    }
    set_build_id(builds_.at(row)["id"].toString());
}

void Launcher::removeGame(const QString& id) {
    const int row = games_.find(id);
    if (row < 0 || (running() && id == game_id_))
        return;
    games_.remove(row);
    game_id_ = valid_id(games_, game_id_);
    emit current_changed();
    save();
}

void Launcher::removeBuild(const QString& id) {
    const int row = builds_.find(id);
    if (row < 0)
        return;
    builds_.remove(row);
    build_id_ = valid_id(builds_, build_id_);
    emit current_changed();
    save();
}

void Launcher::renameBuild(const QString& id, const QString& name) {
    const int row = builds_.find(id);
    if (row < 0 || name.trimmed().isEmpty())
        return;
    QJsonObject build = builds_.at(row);
    build["name"] = name.trimmed();
    builds_.replace(row, build);
    save();
}

void Launcher::addProfile(const QString& copy_of) {
    QJsonObject profile = profiles_.at(profiles_.find(copy_of)); // empty when there is none
    profile["name"] = profile.isEmpty() ? "New profile" : profile["name"].toString() + " (copy)";
    profile["id"] = new_id();
    profiles_.append(profile);
    set_profile_id(profile["id"].toString());
}

void Launcher::editProfile(const QString& id, const QString& key, const QJsonValue& value) {
    const int row = profiles_.find(id);
    if (row < 0 || (key == "name" && value.toString().trimmed().isEmpty()))
        return;
    QJsonObject profile = profiles_.at(row);
    if (profile.value(key) == value)
        return;
    profile[key] = value;
    profiles_.replace(row, profile);
    save();
}

void Launcher::removeProfile(const QString& id) {
    const int row = profiles_.find(id);
    if (row < 0 || profiles_.count() == 1)
        return;
    profiles_.remove(row);
    profile_id_ = valid_id(profiles_, profile_id_);
    emit current_changed();
    save();
}

LaunchPlan Launcher::plan() const {
    return launch_plan(profiles_.at(profiles_.find(profile_id_)),
                       builds_.at(builds_.find(build_id_))["exe"].toString(),
                       games_.at(games_.find(game_id_))["path"].toString());
}

void Launcher::play() {
    const int row = games_.find(game_id_);
    if (running() || row < 0 || builds_.find(build_id_) < 0)
        return;
    QJsonObject game = games_.at(row);
    const TitleConfig title = title_config_read(game["path"].toString());
    add_derived(&game, title);
    games_.replace(row, game);
    if (!title.problem.isEmpty()) {
        emit failed(title.problem);
        return;
    }
    const LaunchPlan launch = plan();
    if (!launch.problem.isEmpty()) {
        emit failed(launch.problem);
        return;
    }
    if (!runner_.start(launch.program, launch.args, launch.environment(), launch.working_dir,
                       new_log_path())) {
        emit failed("Could not start " + launch.program);
        return;
    }
    emit running_changed();
}

// Makes room for one more log within the number kept per game.
QString Launcher::new_log_path() const {
    QDir dir(data_dir_ + "/logs/" + game_id_);
    dir.mkpath(".");
    const int keep = qMax(1, config_["settings"].toObject()["keepLogsPerGame"].toInt(10));
    const QStringList logs = dir.entryList({"*.log"}, QDir::Files, QDir::Name); // named by time: oldest first
    for (int i = 0; i <= logs.size() - keep; i++)
        dir.remove(logs[i]);
    return dir.filePath(QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss-zzz") + ".log");
}

void Launcher::on_finished(quint32 exit_code) {
    // Still the game that was started: it can't be switched or removed while it runs.
    const int row = games_.find(game_id_);
    QJsonObject game = games_.at(row);
    game["lastRun"] = QJsonObject{{"at", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                                  {"exitCode", qint64(exit_code)}};
    games_.replace(row, game);
    save();
    emit running_changed();
}

QString Launcher::fileDate(const QString& path) const {
    return QLocale().toString(QFileInfo(path).lastModified(), QLocale::ShortFormat);
}

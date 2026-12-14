#pragma once

#include <QDir>
#include <QJsonObject>
#include <QObject>
#include <QQmlEngine>
#include <QUrl>

#include "json_list_model.h"
#include "launch_plan.h"
#include "runner.h"

// Everything the pages show and do. There can be several games, sludgemu builds and profiles, but one of
// each is current: that game is the one shown, and Play runs it with that build and profile.
class Launcher : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(JsonListModel* games READ games CONSTANT)
    Q_PROPERTY(JsonListModel* builds READ builds CONSTANT)
    Q_PROPERTY(JsonListModel* profiles READ profiles CONSTANT)
    Q_PROPERTY(QString gameId READ game_id WRITE set_game_id NOTIFY current_changed)
    Q_PROPERTY(QString buildId READ build_id WRITE set_build_id NOTIFY current_changed)
    Q_PROPERTY(QString profileId READ profile_id WRITE set_profile_id NOTIFY current_changed)
    Q_PROPERTY(QString commandLine READ command_line NOTIFY plan_changed)
    Q_PROPERTY(QString planProblem READ plan_problem NOTIFY plan_changed)
    // Where sludgemu keeps its titles' data. It can't be told to use another place: this only says where to
    // look, for when that isn't the profile's %LOCALAPPDATA%.
    Q_PROPERTY(QString dataRoot READ data_root WRITE set_data_root NOTIFY plan_changed)
    Q_PROPERTY(QString titleDir READ title_dir NOTIFY plan_changed) // empty if there can't be one
    Q_PROPERTY(QVariantList logs READ logs NOTIFY logs_changed)     // {name, path}, the newest first
    Q_PROPERTY(bool amoled READ amoled WRITE set_amoled NOTIFY amoled_changed) // the black theme
    Q_PROPERTY(bool running READ running NOTIFY running_changed)
    Q_PROPERTY(QString loadError READ load_error CONSTANT)
  public:
    explicit Launcher(QObject* parent = nullptr);

    JsonListModel* games() { return &games_; }
    JsonListModel* builds() { return &builds_; }
    JsonListModel* profiles() { return &profiles_; }
    QString game_id() const { return game_id_; }
    QString build_id() const { return build_id_; }
    QString profile_id() const { return profile_id_; }
    QString command_line() const { return plan().command_line(); }
    QString plan_problem() const { return plan().problem; }
    QString data_root() const { return config_["settings"].toObject()["dataRoot"].toString(); }
    bool amoled() const { return config_["settings"].toObject()["amoled"].toBool(); }
    QString title_dir() const;
    QVariantList logs() const;
    bool running() const { return runner_.running(); }
    QString load_error() const { return load_error_; }

    void set_game_id(const QString& id); // not while a game runs
    void set_build_id(const QString& id);
    void set_profile_id(const QString& id);
    void set_data_root(const QString& path); // empty for the default
    void set_amoled(bool on);

    // Both make what they add current, as they do with one that is already there.
    Q_INVOKABLE void addGame(const QUrl& url);
    Q_INVOKABLE void addBuild(const QUrl& url);
    // Only takes it off the list: no file of it is touched.
    Q_INVOKABLE void removeGame(const QString& id);
    Q_INVOKABLE void removeBuild(const QString& id);
    Q_INVOKABLE void renameBuild(const QString& id, const QString& name);
    // A new one, or a copy of the one given, made current.
    Q_INVOKABLE void addProfile(const QString& copy_of = {});
    Q_INVOKABLE void editProfile(const QString& id, const QString& key, const QJsonValue& value);
    Q_INVOKABLE void removeProfile(const QString& id); // the last one stays
    Q_INVOKABLE void play();
    // For the current game, next to which sludgemu must not be running.
    Q_INVOKABLE void purgeShaderCache();
    // In place of the one there may be, which could lead to where the launcher was before.
    Q_INVOKABLE bool createDesktopShortcut();
    // Shows a file or folder in its own program.
    Q_INVOKABLE void open(const QString& path);
    // When a file was last written, empty if there is none.
    Q_INVOKABLE QString fileDate(const QString& path) const;

  signals:
    void failed(const QString& message);
    void current_changed();
    void plan_changed();
    void amoled_changed();
    void running_changed();
    void logs_changed();
    void purged();

  private:
    LaunchPlan plan() const;
    void save();
    void on_finished(quint32 exit_code);
    QDir log_dir() const;
    QString new_log_path() const;

    QString data_dir_;
    QString load_error_;
    QJsonObject config_; // as read: save() puts the lists and settings below back into it
    JsonListModel games_;
    JsonListModel builds_;
    JsonListModel profiles_;
    QString game_id_;
    QString build_id_;
    QString profile_id_;
    Runner runner_;
};

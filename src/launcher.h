#pragma once

#include <QJsonObject>
#include <QObject>
#include <QQmlEngine>
#include <QUrl>

#include "json_list_model.h"
#include "runner.h"

// Everything the pages show and do. There can be several games and sludgemu builds, but one of each is
// current: that game is the one shown, and Play runs it with that build.
class Launcher : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(JsonListModel* games READ games CONSTANT)
    Q_PROPERTY(JsonListModel* builds READ builds CONSTANT)
    Q_PROPERTY(QString gameId READ game_id WRITE set_game_id NOTIFY current_changed)
    Q_PROPERTY(QString buildId READ build_id WRITE set_build_id NOTIFY current_changed)
    Q_PROPERTY(bool running READ running NOTIFY running_changed)
    Q_PROPERTY(QString loadError READ load_error CONSTANT)
  public:
    explicit Launcher(QObject* parent = nullptr);

    JsonListModel* games() { return &games_; }
    JsonListModel* builds() { return &builds_; }
    QString game_id() const { return game_id_; }
    QString build_id() const { return build_id_; }
    bool running() const { return runner_.running(); }
    QString load_error() const { return load_error_; }

    void set_game_id(const QString& id); // not while a game runs
    void set_build_id(const QString& id);

    // Both make what they add current, as they do with one that is already there.
    Q_INVOKABLE void addGame(const QUrl& url);
    Q_INVOKABLE void addBuild(const QUrl& url);
    // Only takes it off the list: no file of it is touched.
    Q_INVOKABLE void removeGame(const QString& id);
    Q_INVOKABLE void removeBuild(const QString& id);
    Q_INVOKABLE void renameBuild(const QString& id, const QString& name);
    Q_INVOKABLE void play();
    // When a file was last written, empty if there is none.
    Q_INVOKABLE QString fileDate(const QString& path) const;

  signals:
    void failed(const QString& message);
    void current_changed();
    void running_changed();

  private:
    void save();
    void on_finished(quint32 exit_code);
    QString new_log_path() const;

    QString data_dir_;
    QString load_error_;
    QJsonObject config_; // as read: save() puts the lists and settings below back into it
    JsonListModel games_;
    JsonListModel builds_;
    QString game_id_;
    QString build_id_;
    Runner runner_;
};

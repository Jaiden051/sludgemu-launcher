#pragma once

#include <QAbstractListModel>
#include <QFile>
#include <QQmlEngine>
#include <QTimer>

// The lines of a sludgemu log that pass a filter, following the file as it grows.
class LogModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString path READ path WRITE set_path NOTIFY path_changed)
    Q_PROPERTY(int minLevel READ min_level WRITE set_min_level NOTIFY filter_changed) // into "TDIWEF"
    Q_PROPERTY(QString search READ search WRITE set_search NOTIFY filter_changed)
    Q_PROPERTY(int count READ count NOTIFY count_changed)
  public:
    explicit LogModel(QObject* parent = nullptr);

    QString path() const { return file_.fileName(); }
    int min_level() const { return min_level_; }
    QString search() const { return search_; }
    int count() const { return int(shown_.size()); }
    void set_path(const QString& path);
    void set_min_level(int level);
    void set_search(const QString& search);

    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    static constexpr int k_max_lines = 50000; // the newest are kept

  signals:
    void path_changed();
    void filter_changed();
    void count_changed();

  private:
    struct Line {
        QString text;
        int level;
    };
    bool passes(const Line& line) const;
    void refilter();
    void read_more();

    QFile file_;
    QTimer timer_;
    QByteArray partial_; // a last line still being written
    int last_level_ = 0;
    int min_level_ = 0;
    QString search_;
    QList<Line> lines_;
    QList<Line> shown_;
};

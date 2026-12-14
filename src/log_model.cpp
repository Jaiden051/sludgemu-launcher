#include "log_model.h"

static constexpr qint64 k_max_read = 16 * 1024 * 1024; // more than k_max_lines usually take

// "[  1.234567] [ 1234] W channel  text": the index of W in "TDIWEF", or -1 for a line that goes on from the
// one before.
static int line_level(const QByteArray& line) {
    if (!line.startsWith('['))
        return -1;
    const qsizetype thread = line.indexOf("] [");
    const qsizetype end = thread < 0 ? -1 : line.indexOf("] ", thread + 3);
    return end < 0 || end + 3 >= line.size() || line[end + 3] != ' '
               ? -1
               : int(QByteArray("TDIWEF").indexOf(line[end + 2]));
}

LogModel::LogModel(QObject* parent) : QAbstractListModel(parent) {
    timer_.setInterval(250);
    connect(&timer_, &QTimer::timeout, this, &LogModel::read_more);
}

void LogModel::set_path(const QString& path) {
    if (path == file_.fileName())
        return;
    timer_.stop();
    file_.close();
    file_.setFileName(path);
    partial_.clear();
    last_level_ = 0;
    lines_.clear();
    refilter();
    if (file_.open(QIODevice::ReadOnly)) {
        if (file_.size() > k_max_read) {
            file_.seek(file_.size() - k_max_read);
            file_.readLine(); // the rest of a line cut in two
        }
        read_more();
        timer_.start();
    }
    emit path_changed();
}

void LogModel::set_min_level(int level) {
    min_level_ = level;
    refilter();
    emit filter_changed();
}

void LogModel::set_search(const QString& search) {
    search_ = search;
    refilter();
    emit filter_changed();
}

bool LogModel::passes(const Line& line) const {
    return line.level >= min_level_ &&
           (search_.isEmpty() || line.text.contains(search_, Qt::CaseInsensitive));
}

void LogModel::refilter() {
    beginResetModel();
    shown_.clear();
    for (const Line& line : lines_) {
        if (passes(line))
            shown_.append(line);
    }
    endResetModel();
    emit count_changed();
}

void LogModel::read_more() {
    const QByteArray data = partial_ + file_.read(k_max_read);
    const qsizetype end = data.lastIndexOf('\n') + 1;
    partial_ = data.mid(end);
    if (!end)
        return;

    QList<Line> added;
    for (qsizetype from = 0; from < end;) {
        const qsizetype to = data.indexOf('\n', from);
        QByteArray line = data.mid(from, to - from);
        from = to + 1;
        if (line.endsWith('\r'))
            line.chop(1);
        const int level = line_level(line);
        if (level >= 0)
            last_level_ = level;
        if (!line.isEmpty())
            added.append({QString::fromUtf8(line), last_level_});
    }
    lines_ += added;
    if (lines_.size() > k_max_lines) {
        // Well below the limit, so that the list isn't rebuilt at every read.
        lines_.remove(0, lines_.size() - k_max_lines * 3 / 4);
        refilter();
        return;
    }
    added.removeIf([this](const Line& line) { return !passes(line); });
    if (added.isEmpty())
        return;
    beginInsertRows({}, count(), count() + int(added.size()) - 1);
    shown_ += added;
    endInsertRows();
    emit count_changed();
}

QVariant LogModel::data(const QModelIndex& index, int role) const {
    const Line line = shown_.value(index.row());
    return role == Qt::UserRole ? QVariant(line.text) : QVariant(line.level);
}

QHash<int, QByteArray> LogModel::roleNames() const {
    return {{Qt::UserRole, "line"}, {Qt::UserRole + 1, "level"}};
}

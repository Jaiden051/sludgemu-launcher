#pragma once

#include <QObject>
#include <QProcessEnvironment>
#include <QStringList>
#include <QWinEventNotifier>

#include <memory>

// Runs one process that outlives the launcher, with its output in a file. A pipe would do for the output
// too, but sludgemu logs synchronously: a launcher slow to read it would stall the title.
class Runner : public QObject {
    Q_OBJECT
  public:
    using QObject::QObject;
    ~Runner() override;

    bool running() const { return process_ != nullptr; }
    // False if the program didn't start, or one is already running.
    bool start(const QString& program, const QStringList& args, const QProcessEnvironment& env,
               const QString& working_dir, const QString& log_path);

  signals:
    void finished(quint32 exit_code);

  private:
    void on_exit();

    void* process_ = nullptr;
    std::unique_ptr<QWinEventNotifier> exit_;
};

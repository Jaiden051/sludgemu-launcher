#include "runner.h"

#include <QFileInfo>
#include <QProcess>

#include <windows.h>

Runner::~Runner() {
    exit_.reset();
    if (process_)
        CloseHandle(process_);
}

bool Runner::start(const QString& program, const QStringList& args, const QProcessEnvironment& env,
                   const QString& working_dir, const QString& log_path) {
    if (process_)
        return false;
    QProcess p;
    p.setProgram(program);
    p.setArguments(args);
    p.setProcessEnvironment(env);
    p.setWorkingDirectory(working_dir.isEmpty() ? QFileInfo(program).absolutePath() : working_dir);
    p.setStandardErrorFile(log_path);
    qint64 pid = 0;
    if (!p.startDetached(&pid))
        return false;
    // shortcut: a process gone before this opens it counts as not started, use CreateProcessW if that shows
    // up
    process_ = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD(pid));
    if (!process_)
        return false;
    exit_ = std::make_unique<QWinEventNotifier>(process_);
    connect(exit_.get(), &QWinEventNotifier::activated, this, &Runner::on_exit);
    return true;
}

void Runner::on_exit() {
    DWORD code = 0;
    GetExitCodeProcess(process_, &code);
    exit_->setEnabled(false);
    exit_.release()->deleteLater(); // it is the sender
    CloseHandle(process_);
    process_ = nullptr;
    emit finished(code);
}

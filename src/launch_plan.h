#pragma once

#include <QJsonObject>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

// What a profile makes of a build and a title: the exact process to start.
//
// A profile holds "options" (sludgemu's flags: true for a plain one, a string for --flag=value), "env" (a
// list of {name, value, enabled}), "extraArgs" and "titleArgs" (as typed, quotes allowed) and "workingDir".
// Only what it sets is passed on, as sludgemu builds differ in the flags they accept.
struct LaunchPlan {
    QString program;
    QStringList args;
    QList<std::pair<QString, QString>> env; // on top of the launcher's own environment
    QString working_dir;                    // empty for the program's folder
    QString problem;                        // why it must not be started, empty when it can

    QProcessEnvironment environment() const;
    QString command_line() const; // to paste into PowerShell
};

LaunchPlan launch_plan(const QJsonObject& profile, const QString& program, const QString& title_path);

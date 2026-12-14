#include "launch_plan.h"

#include <QDir>
#include <QJsonArray>
#include <QProcess>

// Variables sludgemu writes files by. It resolves them after it has moved to the title's folder, so a
// relative path would put those files there.
static const QStringList k_output_paths = {"SLUDGE_CAPTURE_DIR", "SLUDGE_PROFILE_PATH", "SLUDGE_SHADER_DUMP",
                                           "SLUDGE_TRACE_TEXTURES_DUMP"};

LaunchPlan launch_plan(const QJsonObject& profile, const QString& program, const QString& title_path) {
    LaunchPlan plan;
    plan.program = program;

    const QJsonObject options = profile["options"].toObject();
    for (auto it = options.begin(); it != options.end(); ++it) {
        if (it.value().toBool())
            plan.args += it.key();
        else if (!it.value().toString().isEmpty())
            plan.args += it.key() + "=" + it.value().toString();
    }
    for (const QString& arg : QProcess::splitCommand(profile["extraArgs"].toString())) {
        // sludgemu takes the first argument without dashes as the title.
        if (!arg.startsWith("--") || arg == "--")
            plan.problem = QString("sludgemu argument \"%1\" doesn't start with --").arg(arg);
        plan.args += arg;
    }
    plan.args += title_path;
    const QStringList title_args = QProcess::splitCommand(profile["titleArgs"].toString());
    if (!title_args.isEmpty())
        plan.args += QStringList{"--"} + title_args;

    for (const QJsonValue& value : profile["env"].toArray()) {
        const QString name = value["name"].toString().trimmed();
        const QString text = value["value"].toString();
        if (!value["enabled"].toBool() || name.isEmpty())
            continue;
        if (name.contains('='))
            plan.problem = QString("Variable name \"%1\" contains an equals sign").arg(name);
        else if (k_output_paths.contains(name, Qt::CaseInsensitive) && QDir::isRelativePath(text))
            plan.problem = name + " needs a full path, or its files end up in the game's folder";
        plan.env.append({name, text});
    }

    plan.working_dir = profile["workingDir"].toString().trimmed();
    if (!plan.working_dir.isEmpty() &&
        (QDir::isRelativePath(plan.working_dir) || !QDir(plan.working_dir).exists()))
        plan.problem = "Working folder not found: " + plan.working_dir;
    return plan;
}

QProcessEnvironment LaunchPlan::environment() const {
    QProcessEnvironment result = QProcessEnvironment::systemEnvironment();
    for (const auto& [name, value] : env)
        result.insert(name, value);
    return result;
}

static QString quoted(QString text) {
    return "'" + text.replace("'", "''") + "'";
}

QString LaunchPlan::command_line() const {
    QString line;
    if (!working_dir.isEmpty())
        line += "cd " + quoted(working_dir) + "; ";
    for (const auto& [name, value] : env)
        line += "${env:" + name + "}=" + quoted(value) + "; ";
    line += "& " + quoted(program);
    for (const QString& arg : args)
        line += " " + quoted(arg);
    return line;
}

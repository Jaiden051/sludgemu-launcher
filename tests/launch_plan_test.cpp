#include <QDir>
#include <QJsonArray>
#include <QTest>

#include "launch_plan.h"

static LaunchPlan plan(const QJsonObject& profile) {
    return launch_plan(profile, "C:\\emu\\sludgemu.exe", "D:\\My Game");
}

static QJsonObject variable(const QString& name, const QString& value, bool enabled = true) {
    return {{"name", name}, {"value", value}, {"enabled", enabled}};
}

static LaunchPlan plan_with(const QJsonArray& env) {
    return plan({{"env", env}});
}

class LaunchPlanTest : public QObject {
    Q_OBJECT
  private slots:
    void empty_profile_adds_nothing() {
        const LaunchPlan p = plan({});
        QCOMPARE(p.args, QStringList{"D:\\My Game"});
        QVERIFY(p.env.isEmpty() && p.problem.isEmpty() && p.working_dir.isEmpty());
        QVERIFY(p.environment() == QProcessEnvironment::systemEnvironment());
    }

    void arguments() {
        const QJsonObject options{
            {"--log-level", "debug"}, {"--gpu-dred", true}, {"--gpu-warp", false}, {"--model", ""}};
        const LaunchPlan p = plan({{"options", options},
                                   {"extraArgs", "--profile=\"C:\\a b\\p.json\"  --break-on-stub"},
                                   {"titleArgs", "-one \"two words\" --three"}});
        const QStringList expected = {"--gpu-dred",
                                      "--log-level=debug",
                                      "--profile=C:\\a b\\p.json",
                                      "--break-on-stub",
                                      "D:\\My Game",
                                      "--",
                                      "-one",
                                      "two words",
                                      "--three"};
        QCOMPARE(p.args, expected);
        QCOMPARE(p.problem, QString());
        for (const char* bad : {"stray", "--gpu-dred --", "-x"})
            QVERIFY(!plan({{"extraArgs", bad}}).problem.isEmpty());
    }

    void variables() {
        const LaunchPlan p = plan_with(
            {variable("A", "1"), variable("B_OFF", "2", false), variable(" ", "3"), variable("PATH", "x")});
        QCOMPARE(p.env.size(), 2);
        QCOMPARE(p.environment().value("A"), "1");
        QVERIFY(!p.environment().contains("B_OFF"));
        QCOMPARE(p.environment().value("Path"), "x"); // replaced, not added
        QVERIFY(!plan_with({variable("A=B", "")}).problem.isEmpty());
    }

    void output_paths_stay_out_of_the_title_folder() {
        const QString name = "SLUDGE_SHADER_DUMP";
        QVERIFY(!plan_with({variable(name, "dump")}).problem.isEmpty());
        QVERIFY(!plan_with({variable(name, "")}).problem.isEmpty());
        QCOMPARE(plan_with({variable(name, "dump", false)}).problem, QString());
        QCOMPARE(plan_with({variable(name, "D:/dump")}).problem, QString());
    }

    void working_folder() {
        QVERIFY(!plan({{"workingDir", "Z:/not/there"}}).problem.isEmpty());
        QVERIFY(!plan({{"workingDir", "."}}).problem.isEmpty());
        QCOMPARE(plan({{"workingDir", QDir::tempPath()}}).problem, QString());
    }

    void command_line() {
        QCOMPARE(plan_with({variable("A", "it's")}).command_line(),
                 "${env:A}='it''s'; & 'C:\\emu\\sludgemu.exe' 'D:\\My Game'");
    }
};

QTEST_GUILESS_MAIN(LaunchPlanTest)
#include "launch_plan_test.moc"

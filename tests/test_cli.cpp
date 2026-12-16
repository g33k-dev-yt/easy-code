#include <QtTest>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "core/cli.h"

using namespace easycode;

class TestCli : public QObject {
    Q_OBJECT

private slots:
    void cliInvocationDetection();
    void versionCommand();
    void helpCommand();
    void lintCleanFile();
    void lintFileWithErrors();
    void lintFileWithWarningSuggestion();
    void lintMissingPath();
    void lintUnreadableFile();
    void unknownCommand();
};

void TestCli::cliInvocationDetection() {
    QVERIFY(isCliInvocation({QStringLiteral("--version")}));
    QVERIFY(isCliInvocation({QStringLiteral("-v")}));
    QVERIFY(isCliInvocation({QStringLiteral("--help")}));
    QVERIFY(isCliInvocation({QStringLiteral("-h")}));
    QVERIFY(isCliInvocation({QStringLiteral("/?")}));
    QVERIFY(isCliInvocation({QStringLiteral("--lint"), QStringLiteral("a.es")}));
    QVERIFY(!isCliInvocation({}));
    QVERIFY(!isCliInvocation({QStringLiteral("demo.es")}));
    // Only the first argument asks for a windowless command.
    QVERIFY(!isCliInvocation({QStringLiteral("demo.es"), QStringLiteral("--lint")}));
}

void TestCli::versionCommand() {
    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--version")}, &out, &err), 0);
    QVERIFY(out.contains(QStringLiteral("Easy-Code")));
    QVERIFY(out.contains(QString::fromLatin1(EASYCODE_VERSION)));
    QVERIFY(err.isEmpty());
}

void TestCli::helpCommand() {
    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--help")}, &out, &err), 0);
    QVERIFY(out.contains(QStringLiteral("Usage:")));
    QVERIFY(out.contains(QStringLiteral("--lint")));
    QVERIFY(out.contains(QStringLiteral("EasyScript")));
    QVERIFY(err.isEmpty());
}

void TestCli::lintCleanFile() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("clean.es"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("function draw() {\n    clear(0)\n}\n");
    file.close();

    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--lint"), path}, &out, &err), 0);
    QVERIFY(out.contains(QStringLiteral("OK: no issues")));
    QVERIFY(err.isEmpty());
}

void TestCli::lintFileWithErrors() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("broken.es"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("function draw() {\n    clear(0)\n");
    file.close();

    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--lint"), path}, &out, &err), 1);
    QVERIFY(out.contains(QStringLiteral(":1:17: error:")));
    QVERIFY(out.contains(QStringLiteral("Unclosed")));
    QVERIFY(out.contains(QStringLiteral("1 issue(s)")));
    QVERIFY(err.isEmpty());
}

void TestCli::lintFileWithWarningSuggestion() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("typo.es"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("function draw() {\n    txt(0, 0, \"hi\", 7)\n}\n");
    file.close();

    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--lint"), path}, &out, &err), 1);
    QVERIFY(out.contains(QStringLiteral(":2:5: warning:")));
    QVERIFY(out.contains(QStringLiteral("Unknown function \"txt\"")));
    QVERIFY(out.contains(QStringLiteral("Did you mean \"text\"?")));
    QVERIFY(out.contains(QStringLiteral("1 warning(s)")));
}

void TestCli::lintMissingPath() {
    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--lint")}, &out, &err), 2);
    QVERIFY(err.contains(QStringLiteral("missing path")));
    QVERIFY(out.isEmpty());
}

void TestCli::lintUnreadableFile() {
    QString out, err;
    QCOMPARE(runCliCommand(
                 {QStringLiteral("--lint"), QStringLiteral("Z:/does/not/exist/nope.es")},
                 &out, &err),
             2);
    QVERIFY(err.contains(QStringLiteral("cannot read")));
    QVERIFY(out.isEmpty());
}

void TestCli::unknownCommand() {
    QString out, err;
    QCOMPARE(runCliCommand({QStringLiteral("--frobnicate")}, &out, &err), 2);
    QVERIFY(err.contains(QStringLiteral("unknown command")));
}

QTEST_MAIN(TestCli)
#include "test_cli.moc"

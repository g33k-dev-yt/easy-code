#include <QtTest>

#include <QDir>
#include <QFile>
#include <QProcessEnvironment>
#include <QTemporaryDir>

#include "core/runtime.h"

using namespace easycode;

namespace {

void touch(const QString &path) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("stub");
}

} // namespace

class TestRuntime : public QObject {
    Q_OBJECT

private slots:
    void overrideWins();
    void missingOverrideStopsSearch();
    void savedPathIsUsed();
    void savedPathFallsThroughWhenMissing();
    void runtimeNextToApp();
    void runtimeInRuntimeSubfolder();
    void runtimeOnPath();
    void nothingFoundReportsSearched();
};

void TestRuntime::overrideWins() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString appDir = temp.filePath(QStringLiteral("app"));
    const QString overridePath = temp.filePath(QStringLiteral("custom/bravo.exe"));
    const QString saved = temp.filePath(QStringLiteral("saved/bravo.exe"));
    touch(overridePath);
    touch(saved);

    QProcessEnvironment env;
    env.insert(QStringLiteral("BRAVO_RUNTIME"), overridePath);
    QString searched;
    const QString found = findBravoRuntime(appDir, env, saved, &searched);
    QCOMPARE(found, QFileInfo(overridePath).absoluteFilePath());
    QVERIFY(searched.contains(QStringLiteral("BRAVO_RUNTIME")));
}

void TestRuntime::missingOverrideStopsSearch() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString saved = temp.filePath(QStringLiteral("saved/bravo.exe"));
    touch(saved);

    QProcessEnvironment env;
    env.insert(QStringLiteral("BRAVO_RUNTIME"), temp.filePath(QStringLiteral("nope/bravo.exe")));
    QString searched;
    const QString found = findBravoRuntime(temp.filePath(QStringLiteral("app")), env, saved, &searched);
    QVERIFY(found.isEmpty());
    QVERIFY(searched.contains(QStringLiteral("not found")));
}

void TestRuntime::savedPathIsUsed() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString saved = temp.filePath(QStringLiteral("saved/bravo.exe"));
    touch(saved);

    QProcessEnvironment env;
    const QString found = findBravoRuntime(temp.filePath(QStringLiteral("app")), env, saved);
    QCOMPARE(found, QFileInfo(saved).absoluteFilePath());
}

void TestRuntime::savedPathFallsThroughWhenMissing() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString appDir = temp.filePath(QStringLiteral("app"));
    const QString beside = QDir(appDir).filePath(QStringLiteral("bravo.exe"));
    touch(beside);

    QProcessEnvironment env;
    const QString found = findBravoRuntime(appDir, env, temp.filePath(QStringLiteral("gone/bravo.exe")));
    QCOMPARE(found, QFileInfo(beside).absoluteFilePath());
}

void TestRuntime::runtimeNextToApp() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString appDir = temp.filePath(QStringLiteral("app"));
    const QString beside = QDir(appDir).filePath(QStringLiteral("bravo.exe"));
    touch(beside);

    QProcessEnvironment env;
    QCOMPARE(findBravoRuntime(appDir, env), QFileInfo(beside).absoluteFilePath());
}

void TestRuntime::runtimeInRuntimeSubfolder() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString appDir = temp.filePath(QStringLiteral("app"));
    const QString beside = QDir(appDir).filePath(QStringLiteral("runtime/bravo.exe"));
    touch(beside);

    QProcessEnvironment env;
    QCOMPARE(findBravoRuntime(appDir, env), QFileInfo(beside).absoluteFilePath());
}

void TestRuntime::runtimeOnPath() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString binDir = temp.filePath(QStringLiteral("tools"));
    const QString onPath = QDir(binDir).filePath(QStringLiteral("bravo.exe"));
    touch(onPath);

    QProcessEnvironment env;
    env.insert(QStringLiteral("PATH"), binDir);
    QCOMPARE(findBravoRuntime(temp.filePath(QStringLiteral("app")), env),
             QFileInfo(onPath).absoluteFilePath());
}

void TestRuntime::nothingFoundReportsSearched() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    QProcessEnvironment env;
    env.insert(QStringLiteral("PATH"), temp.filePath(QStringLiteral("empty")));
    QString searched;
    const QString found = findBravoRuntime(temp.filePath(QStringLiteral("app")), env, QString(), &searched);
    QVERIFY(found.isEmpty());
    QVERIFY(searched.contains(QStringLiteral("bravo.exe")));
    QVERIFY(searched.contains(QStringLiteral("PATH")));
}

QTEST_MAIN(TestRuntime)
#include "test_runtime.moc"

#include <QtTest>

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>

#include "core/lint.h"

using namespace easycode;

namespace {

QString readText(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return QString();
    return QString::fromUtf8(file.readAll());
}

// Finds the Bravo runtime sources: BRAVO_SOURCE_DIR wins, otherwise the
// sibling checkout next to Easy-Code.
QString bravoSourceDir() {
    const QString env = qEnvironmentVariable("BRAVO_SOURCE_DIR").trimmed();
    if (!env.isEmpty()) return env;
    // The test exe runs from <EasyCode>/Source/build/tests (or a similar
    // build folder), so the sibling checkout is a few levels up.
    const QDir appDir(QCoreApplication::applicationDirPath());
    for (const QString &relative : {QStringLiteral("../../../../Bravo/Source"),
                                    QStringLiteral("../../../Bravo/Source"),
                                    QStringLiteral("../../Bravo/Source")}) {
        const QString sibling = appDir.filePath(relative);
        if (QFile::exists(QDir(sibling).filePath(QStringLiteral("src/bravo_core/lexer.cpp"))))
            return QDir(sibling).absolutePath();
    }
    return QString();
}

QSet<QString> quotedWords(const QString &text) {
    QSet<QString> out;
    const QRegularExpression re(QStringLiteral("\"([a-z_]+)\""));
    auto it = re.globalMatch(text);
    while (it.hasNext()) out.insert(it.next().captured(1));
    return out;
}

} // namespace

class TestLint : public QObject {
    Q_OBJECT

private slots:
    void keywordListIsExact();
    void builtinListIsExact();
    void buttonListIsExact();
    void listsAgreeWithBravoRuntimeSource();
    void cleanProgramHasNoDiagnostics();
    void unclosedBraceIsReported();
    void extraBraceIsReported();
    void unclosedStringIsReported();
    void nonAsciiIsReported();
    void unknownFunctionGetsSuggestion();
    void userFunctionIsNotFlagged();
    void commentIsIgnored();
    void bracesInsideStringsAreIgnored();
    void unterminatedStringIsNotSwallowedByComment();
};

void TestLint::keywordListIsExact() {
    QCOMPARE(easyScriptKeywords().size(), 14);
    for (const QString &w : {QStringLiteral("let"), QStringLiteral("function"), QStringLiteral("if"),
                             QStringLiteral("else"), QStringLiteral("while"), QStringLiteral("for"),
                             QStringLiteral("in"), QStringLiteral("return"), QStringLiteral("true"),
                             QStringLiteral("false"), QStringLiteral("nil"), QStringLiteral("and"),
                             QStringLiteral("or"), QStringLiteral("not")})
        QVERIFY2(easyScriptKeywords().contains(w), qPrintable(w));
}

void TestLint::builtinListIsExact() {
    const QStringList expected = {
        QStringLiteral("clear"),       QStringLiteral("pixel"),
        QStringLiteral("rect"),        QStringLiteral("outline"),
        QStringLiteral("line"),        QStringLiteral("text"),
        QStringLiteral("camera"),      QStringLiteral("button"),
        QStringLiteral("button_pressed"), QStringLiteral("button_released"),
        QStringLiteral("play"),        QStringLiteral("stop_audio"),
        QStringLiteral("random"),      QStringLiteral("random_seed"),
        QStringLiteral("save_get"),    QStringLiteral("save_set"),
        QStringLiteral("log"),         QStringLiteral("sprite"),
        QStringLiteral("map_draw"),    QStringLiteral("language"),
    };
    QCOMPARE(easyScriptBuiltins(), expected);
}

void TestLint::buttonListIsExact() {
    const QStringList expected = {
        QStringLiteral("up"),    QStringLiteral("down"),  QStringLiteral("left"),
        QStringLiteral("right"), QStringLiteral("a"),     QStringLiteral("b"),
        QStringLiteral("start"), QStringLiteral("select"),
    };
    QCOMPARE(easyScriptButtons(), expected);
}

// Drift guard: the tables above are copies of lists that live in the Bravo
// runtime. If the runtime gains or renames a keyword, built-in or button, this
// test fails until Easy-Code is updated.
void TestLint::listsAgreeWithBravoRuntimeSource() {
    const QString source = bravoSourceDir();
    if (source.isEmpty())
        QSKIP("Set BRAVO_SOURCE_DIR to the Bravo Source folder to compare against the runtime");

    const QString lexer = readText(QDir(source).filePath(QStringLiteral("src/bravo_core/lexer.cpp")));
    const QString api = readText(QDir(source).filePath(QStringLiteral("src/bravo_core/game_api.cpp")));
    const QString input = readText(QDir(source).filePath(QStringLiteral("src/bravo_core/input.h")));
    QVERIFY2(!lexer.isEmpty() && !api.isEmpty() && !input.isEmpty(),
             "Bravo runtime sources were not readable");

    // Keywords: the "kw" map in lexSource().
    const int kwStart = lexer.indexOf(QStringLiteral("kw = {"));
    const int kwEnd = lexer.indexOf(QStringLiteral("};"), kwStart);
    QVERIFY(kwStart >= 0 && kwEnd > kwStart);
    const QString kwBlock = lexer.mid(kwStart, kwEnd - kwStart);
    QSet<QString> runtimeKeywords;
    {
        const QRegularExpression re(QStringLiteral("\\{\"([a-z_]+)\""));
        auto it = re.globalMatch(kwBlock);
        while (it.hasNext()) runtimeKeywords.insert(it.next().captured(1));
    }
    QCOMPARE(QSet<QString>(easyScriptKeywords().begin(), easyScriptKeywords().end()),
             runtimeKeywords);

    // Built-ins: the first string of each row of kBuiltins = { ... } in
    // easyScriptBuiltins() (Bravo 0.1.2 moved isBuiltinName() to this table).
    const int builtinsStart = api.indexOf(QStringLiteral("kBuiltins = {"));
    QVERIFY(builtinsStart >= 0);
    const int builtinsEnd = api.indexOf(QStringLiteral("};"), builtinsStart);
    QVERIFY(builtinsEnd > builtinsStart);
    QSet<QString> runtimeBuiltins;
    {
        const QRegularExpression re(QStringLiteral("\\{\"([a-z_]+)\""));
        auto it = re.globalMatch(api.mid(builtinsStart, builtinsEnd - builtinsStart));
        while (it.hasNext()) runtimeBuiltins.insert(it.next().captured(1));
    }
    QCOMPARE(QSet<QString>(easyScriptBuiltins().begin(), easyScriptBuiltins().end()),
             runtimeBuiltins);

    // Buttons: the string literals in buttonName().
    const int buttonStart = input.indexOf(QStringLiteral("buttonName"));
    QVERIFY(buttonStart >= 0);
    const int buttonEnd = input.indexOf(QStringLiteral("}"), input.indexOf(QLatin1Char('{'), buttonStart));
    const QSet<QString> runtimeButtons =
        quotedWords(input.mid(buttonStart, buttonEnd - buttonStart));
    QCOMPARE(QSet<QString>(easyScriptButtons().begin(), easyScriptButtons().end()),
             runtimeButtons);
}

void TestLint::cleanProgramHasNoDiagnostics() {
    const QString src = QStringLiteral(
        "let x = 1\n"
        "function helper(a) {\n"
        "    return a + 1\n"
        "}\n"
        "function draw() {\n"
        "    clear(0)\n"
        "    rect(helper(x), 2, 8, 8, 15)\n"
        "    if button(\"left\") {\n"
        "        x -= 1\n"
        "    }\n"
        "}\n");
    const QVector<Diagnostic> d = lintEasyScript(src);
    QVERIFY2(d.isEmpty(), d.isEmpty() ? "" : qPrintable(d.first().message));
}

void TestLint::unclosedBraceIsReported() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function draw() {\n"
        "    clear(0)\n"));
    QVERIFY(!d.isEmpty());
    QCOMPARE(d.first().line, 1);
    QCOMPARE(d.first().column, 17);
    QCOMPARE(d.first().severity, Diagnostic::Error);
    QVERIFY(d.first().message.contains(QLatin1Char('{')));
}

void TestLint::extraBraceIsReported() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function draw() {\n"
        "    clear(0)\n"
        "}\n"
        "}\n"));
    QVERIFY(!d.isEmpty());
    QCOMPARE(d.first().line, 4);
    QCOMPARE(d.first().severity, Diagnostic::Error);
}

void TestLint::unclosedStringIsReported() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function draw() {\n"
        "    text(2, 2, \"hej, 1)\n"
        "}\n"));
    bool found = false;
    for (const Diagnostic &diag : d) {
        if (diag.message.contains(QStringLiteral("not closed"))) {
            found = true;
            QCOMPARE(diag.line, 2);
            QCOMPARE(diag.column, 16);
            QCOMPARE(diag.severity, Diagnostic::Error);
        }
    }
    QVERIFY2(found, "unclosed string was not reported");
}

void TestLint::nonAsciiIsReported() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "let zoo = 1\n"
        "let żółw = 2\n"));
    bool found = false;
    for (const Diagnostic &diag : d) {
        if (diag.line == 2 && diag.message.contains(QStringLiteral("ASCII"))) {
            found = true;
            QCOMPARE(diag.column, 5);
            QCOMPARE(diag.severity, Diagnostic::Error);
            QVERIFY(!diag.suggestion.isEmpty());
        }
    }
    QVERIFY2(found, "non-ASCII character was not reported");
}

void TestLint::unknownFunctionGetsSuggestion() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function draw() {\n"
        "    txt(4, 4, \"SCORE\", 7)\n"
        "}\n"));
    QCOMPARE(d.size(), 1);
    QCOMPARE(d.first().line, 2);
    QCOMPARE(d.first().column, 5);
    QCOMPARE(d.first().severity, Diagnostic::Warning);
    QVERIFY(d.first().message.contains(QStringLiteral("txt")));
    QVERIFY(d.first().suggestion.contains(QStringLiteral("text")));
}

void TestLint::userFunctionIsNotFlagged() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function move(dx) {\n"
        "    log(dx)\n"
        "}\n"
        "function update(dt) {\n"
        "    move(dt)\n"
        "}\n"));
    QVERIFY(d.isEmpty());
}

void TestLint::commentIsIgnored() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "# clear(0 and { and \"open\n"
        "let x = 1 # mystery(1)\n"));
    QVERIFY(d.isEmpty());
}

void TestLint::bracesInsideStringsAreIgnored() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "function draw() {\n"
        "    text(0, 0, \"{ [ ( }\", 7)\n"
        "}\n"));
    QVERIFY(d.isEmpty());
}

void TestLint::unterminatedStringIsNotSwallowedByComment() {
    const QVector<Diagnostic> d = lintEasyScript(QStringLiteral(
        "let x = 1 # \"quoted comment\"\n"
        "let y = 2\n"));
    QVERIFY(d.isEmpty());
}

QTEST_MAIN(TestLint)
#include "test_lint.moc"

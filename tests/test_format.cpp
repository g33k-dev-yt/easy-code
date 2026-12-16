#include <QtTest>

#include "core/format.h"

using namespace easycode;

class TestFormat : public QObject {
    Q_OBJECT

private slots:
    void indentsAndSpaces();
    void binaryOperatorsGetSpaces();
    void unarySignsStayAttached();
    void callsAndKeywords();
    void commaAndBrackets();
    void commentsStayWithCode();
    void stringsAreNeverChanged();
    void closesDedentAndOpensIndent();
    void blankLinesCollapse();
    void crlfBecomesLf();
    void emptyFileStaysEmpty();
    void alreadyFormattedIsUnchanged();
    void idempotentOnFragment();
    void idempotentOnMessyScript();
};

void TestFormat::indentsAndSpaces() {
    const QString in = QStringLiteral(
        "function draw() {\n"
        "clear( 0 )\n"
        "}\n");
    const QString expected = QStringLiteral(
        "function draw() {\n"
        "    clear(0)\n"
        "}\n");
    QCOMPARE(formatEasyScript(in), expected);
}

void TestFormat::binaryOperatorsGetSpaces() {
    QCOMPARE(formatEasyScript(QStringLiteral("let x=1+2*3\n")),
             QStringLiteral("let x = 1 + 2 * 3\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("x+=1\n")), QStringLiteral("x += 1\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("if a==b { x=1 }\n")),
             QStringLiteral("if a == b { x = 1 }\n"));
}

void TestFormat::unarySignsStayAttached() {
    QCOMPARE(formatEasyScript(QStringLiteral("let x = -1\n")), QStringLiteral("let x = -1\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("move(-speed * dt)\n")),
             QStringLiteral("move(-speed * dt)\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("let y = a - -b\n")),
             QStringLiteral("let y = a - -b\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("if not (a and b) {\n}\n")),
             QStringLiteral("if not (a and b) {\n}\n"));
}

void TestFormat::callsAndKeywords() {
    QCOMPARE(formatEasyScript(QStringLiteral("if(x>1){\nclear(0)\n}\n")),
             QStringLiteral("if (x > 1) {\n    clear(0)\n}\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("while(x<10){\nx+=1\n}\n")),
             QStringLiteral("while (x < 10) {\n    x += 1\n}\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("let s = save_get( \"score\" )\n")),
             QStringLiteral("let s = save_get(\"score\")\n"));
}

void TestFormat::commaAndBrackets() {
    QCOMPARE(formatEasyScript(QStringLiteral("let a = [1,2 ,3]\n")),
             QStringLiteral("let a = [1, 2, 3]\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("let b = a[ 0 ]\n")),
             QStringLiteral("let b = a[0]\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("rect(1,2,3,4,5)\n")),
             QStringLiteral("rect(1, 2, 3, 4, 5)\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("if k >= 4 { df = rdf[k] ;dr = rdr[k] }\n")),
             QStringLiteral("if k >= 4 { df = rdf[k]; dr = rdr[k] }\n"));
}

void TestFormat::commentsStayWithCode() {
    QCOMPARE(formatEasyScript(QStringLiteral("let x=1   # set x\n")),
             QStringLiteral("let x = 1 # set x\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("#   indented comment\n")),
             QStringLiteral("#   indented comment\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("function draw() {\n# note\nclear(0)\n}\n")),
             QStringLiteral("function draw() {\n    # note\n    clear(0)\n}\n"));
}

void TestFormat::stringsAreNeverChanged() {
    QCOMPARE(formatEasyScript(QStringLiteral("text(0,0,\"a  b { (\",1)\n")),
             QStringLiteral("text(0, 0, \"a  b { (\", 1)\n"));
    QCOMPARE(formatEasyScript(QStringLiteral("log(\"keep   # not a comment\")\n")),
             QStringLiteral("log(\"keep   # not a comment\")\n"));
}

void TestFormat::closesDedentAndOpensIndent() {
    const QString in = QStringLiteral(
        "function update(dt) {\n"
        "if button(\"left\") {\n"
        "move(-dt)\n"
        "} else {\n"
        "move(dt)\n"
        "}\n"
        "}\n");
    const QString expected = QStringLiteral(
        "function update(dt) {\n"
        "    if button(\"left\") {\n"
        "        move(-dt)\n"
        "    } else {\n"
        "        move(dt)\n"
        "    }\n"
        "}\n");
    QCOMPARE(formatEasyScript(in), expected);
}

void TestFormat::blankLinesCollapse() {
    const QString in = QStringLiteral(
        "\n\nlet x = 1\n\n\n\nlet y = 2\n\n\n");
    QCOMPARE(formatEasyScript(in), QStringLiteral("let x = 1\n\nlet y = 2\n"));
}

void TestFormat::crlfBecomesLf() {
    const QString in = QStringLiteral("let x = 1\r\nlet y = 2\r\n");
    QCOMPARE(formatEasyScript(in), QStringLiteral("let x = 1\nlet y = 2\n"));
    QVERIFY(!formatEasyScript(in).contains(QLatin1Char('\r')));
}

void TestFormat::emptyFileStaysEmpty() {
    QCOMPARE(formatEasyScript(QString()), QString());
    QCOMPARE(formatEasyScript(QStringLiteral("\n\n   \n")), QString());
}

void TestFormat::alreadyFormattedIsUnchanged() {
    const QString src = QStringLiteral(
        "# Tiny script\n"
        "\n"
        "let score = 0\n"
        "\n"
        "function update(dt) {\n"
        "    if button_pressed(\"a\") and score >= 0 {\n"
        "        score += 1\n"
        "    }\n"
        "}\n"
        "\n"
        "function draw() {\n"
        "    clear(0)\n"
        "    text(4, 4, \"SCORE\", 7)\n"
        "    rect(0, 0, 159, 119, 1)\n"
        "}\n");
    QCOMPARE(formatEasyScript(src), src);
}

void TestFormat::idempotentOnFragment() {
    const QString src = QStringLiteral("function draw() {\nclear(0)\n}\n");
    const QString once = formatEasyScript(src);
    QCOMPARE(formatEasyScript(once), once);
}

void TestFormat::idempotentOnMessyScript() {
    const QString src = QStringLiteral(
        "function update(dt){\n"
        "if button(\"left\"){\n"
        "move(-speed*dt)\n"
        "}else{\n"
        "move( speed * dt )\n"
        "}\n"
        "}\n"
        "function draw( ){\n"
        "clear(0)\n"
        "txt( 0,0,\"hi  there\",7)\n"
        "}\n");
    const QString once = formatEasyScript(src);
    QCOMPARE(formatEasyScript(once), once);
    QVERIFY(once.contains(QStringLiteral("    if button(\"left\") {\n")));
    QVERIFY(once.contains(QStringLiteral("        move(-speed * dt)\n")));
    QVERIFY(once.contains(QStringLiteral("    } else {\n")));
    QVERIFY(once.contains(QStringLiteral("    txt(0, 0, \"hi  there\", 7)\n")));
}

QTEST_MAIN(TestFormat)
#include "test_format.moc"

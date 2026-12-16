#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>

#include "core/format.h"
#include "ui/editor.h"
#include "ui/highlighter.h"
#include "ui/main_window.h"
#include "ui/theme.h"

using namespace easycode;

namespace {

struct EnvGuard {
    QByteArray name;
    bool had = false;
    QByteArray old;
    EnvGuard(const char *n, const QByteArray &value) : name(n) {
        had = qEnvironmentVariableIsSet(n);
        if (had) old = qgetenv(n);
        qputenv(n, value);
    }
    EnvGuard(const char *n) : name(n) {
        had = qEnvironmentVariableIsSet(n);
        if (had) old = qgetenv(n);
        qunsetenv(n);
    }
    ~EnvGuard() {
        if (had)
            qputenv(name.constData(), old);
        else
            qunsetenv(name.constData());
    }
};

QAction *findAction(QObject *root, const QString &text) {
    for (QAction *a : root->findChildren<QAction *>()) {
        if (a->text() == text) return a;
    }
    return nullptr;
}

} // namespace

class TestUi : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void brandingAndTopBar();
    void startsWithUntitledDocument();
    void themeUsesSharedPalette();
    void editingMarksDirtyAndLintReports();
    void lintRunsAutomaticallyWhileTyping();
    void openSaveAndRecent();
    void formatCurrentIsIdempotent();
    void findAndReplace();
    void findDialogButtonsWork();
    void settingsDialogStoresRuntimePath();
    void checkRunsTheRealRuntime();
    void realRuntimeCheckIfAvailable();
    void checkWithoutRuntimeExplainsWhy();
    void runNeedsASavedScript();
    void shortcutsDialogExists();
    void cleanTabCloses();
    void actionsHaveExpectedShortcuts();
};

void TestUi::initTestCase() {
    QCoreApplication::setOrganizationName(QStringLiteral("Moron Bytes Test"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("moronbytes.test"));
    QCoreApplication::setApplicationName(QStringLiteral("EasyCodeTest"));
}

void TestUi::init() {
    QSettings().clear();
    qunsetenv("BRAVO_RUNTIME");
    qunsetenv("BRAVO_EXE");
}

void TestUi::brandingAndTopBar() {
    MainWindow window;
    QCOMPARE(MainWindow::baseTitle(),
             QStringLiteral("Easy-Code \u2014 A Moron Bytes Game Studio Product"));
    QCOMPARE(window.windowTitle(), MainWindow::baseTitle());
    for (const char *name : {"newButton", "openButton", "saveButton", "checkButton", "runButton",
                             "formatButton", "findButton", "settingsButton"}) {
        QVERIFY2(window.findChild<QPushButton *>(QString::fromLatin1(name)) != nullptr, name);
    }
    QVERIFY(window.findChild<QLabel *>(QStringLiteral("runtimeLabel")) != nullptr);
    QVERIFY(window.findChild<QLabel *>(QStringLiteral("problemLabel")) != nullptr);
    QVERIFY(window.findChild<QLabel *>(QStringLiteral("positionLabel")) != nullptr);
}

void TestUi::startsWithUntitledDocument() {
    MainWindow window;
    QCOMPARE(window.documentCount(), 1);
    QVERIFY(window.currentEditor() != nullptr);
    const QString text = window.currentEditor()->toPlainText();
    QVERIFY(text.contains(QStringLiteral("function draw()")));
    QVERIFY(text.contains(QStringLiteral("clear(0)")));
    QVERIFY(window.currentDiagnostics().isEmpty());
    QCOMPARE(window.tabsWidget()->tabText(0), QStringLiteral("untitled-1.es"));

    const QString reference = window.referenceText();
    QVERIFY(reference.contains(QStringLiteral("BUTTON NAMES")));
    QVERIFY(reference.contains(QStringLiteral("button_released")));
    QVERIFY(reference.contains(QStringLiteral("map_draw")));
    QVERIFY(reference.contains(QStringLiteral("while")));
    QVERIFY(reference.contains(QStringLiteral("ASCII only")));
}

void TestUi::themeUsesSharedPalette() {
    const QString qss = Theme::styleSheet();
    QVERIFY(qss.contains(QStringLiteral("#171A21")));
    QVERIFY(qss.contains(QStringLiteral("#222631")));
    QVERIFY(qss.contains(QStringLiteral("#F1EBDD")));
    QVERIFY(qss.contains(QStringLiteral("#F2B66D")));
    QVERIFY(qss.contains(QStringLiteral("#B7F34C")));
    QVERIFY(qss.contains(QStringLiteral("#83C995")));
    QCOMPARE(EasyScriptHighlighter::keywordColor(), Theme::Pink());
    QCOMPARE(EasyScriptHighlighter::builtinColor(), Theme::Lime());
    QCOMPARE(EasyScriptHighlighter::errorColor(), Theme::Error());
    // Nothing may silently become pure black or white.
    QVERIFY(Theme::Bg() != QColor(Qt::black));
    QVERIFY(Theme::Text() != QColor(Qt::white));
}

void TestUi::editingMarksDirtyAndLintReports() {
    MainWindow window;
    CodeEditor *editor = window.currentEditor();
    QVERIFY(editor != nullptr);

    editor->setPlainText(QStringLiteral(
        "function draw() {\n"
        "    txt(0, 0, \"x\", 7)\n"
        "}\n"));
    QVERIFY(window.tabsWidget()->tabText(0).endsWith(QLatin1Char('*')));
    window.lintNow();

    const QVector<Diagnostic> diags = window.currentDiagnostics();
    QCOMPARE(diags.size(), 1);
    QCOMPARE(diags.first().severity, Diagnostic::Warning);
    QCOMPARE(diags.first().line, 2);
    QCOMPARE(window.problemListWidget()->count(), 1);
    QVERIFY(window.problemListWidget()->item(0)->text().contains(QStringLiteral("Did you mean \"text\"?")));
    QCOMPARE(window.findChild<QLabel *>(QStringLiteral("problemLabel"))->text(),
             QStringLiteral("1 warning"));

    window.activateProblem(0);
    QCOMPARE(editor->textCursor().blockNumber(), 1);
    QCOMPARE(editor->textCursor().positionInBlock(), 4);
    QCOMPARE(window.findChild<QLabel *>(QStringLiteral("positionLabel"))->text(),
             QStringLiteral("Ln 2, Col 5"));
}

void TestUi::lintRunsAutomaticallyWhileTyping() {
    MainWindow window;
    window.currentEditor()->setPlainText(QStringLiteral(
        "function draw() {\n"
        "    clear(0)\n"));
    QTRY_VERIFY_WITH_TIMEOUT(window.problemListWidget()->count() > 0, 3000);
    QVERIFY(window.currentDiagnostics().first().message.contains(QStringLiteral("Unclosed")));
    QCOMPARE(window.findChild<QLabel *>(QStringLiteral("problemLabel"))->text(),
             QStringLiteral("1 error"));
}

void TestUi::openSaveAndRecent() {
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("demo.es"));
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("let speed = 60\nfunction draw() {\n    clear(0)\n}\n");
    }

    MainWindow window;
    QVERIFY(window.openPath(path));
    QCOMPARE(window.documentCount(), 2);
    QCOMPARE(window.currentEditor()->toPlainText(),
             QStringLiteral("let speed = 60\nfunction draw() {\n    clear(0)\n}\n"));
    QCOMPARE(window.tabsWidget()->tabText(window.currentIndex()), QStringLiteral("demo.es"));
    QVERIFY(window.outputText().contains(QStringLiteral("Opened")));
    QVERIFY(QSettings().value(QStringLiteral("recentFiles")).toStringList().contains(
        QFileInfo(path).absoluteFilePath()));

    // Opening the same file again focuses the existing tab.
    QVERIFY(window.openPath(path));
    QCOMPARE(window.documentCount(), 2);

    // A missing file is reported, not opened.
    QVERIFY(!window.openPath(temp.filePath(QStringLiteral("missing.es"))));
    QCOMPARE(window.documentCount(), 2);
    QVERIFY(window.outputText().contains(QStringLiteral("Could not open")));

    // Editing + Save As writes UTF-8 exactly and clears the dirty marker.
    window.currentEditor()->setPlainText(QStringLiteral("let x = 1\n"));
    QVERIFY(window.tabsWidget()->tabText(window.currentIndex()).endsWith(QLatin1Char('*')));
    const QString copy = temp.filePath(QStringLiteral("copy.es"));
    QVERIFY(window.saveCurrentTo(copy));
    QFile saved(copy);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(saved.readAll()), QStringLiteral("let x = 1\n"));
    saved.close();
    QCOMPARE(window.tabsWidget()->tabText(window.currentIndex()), QStringLiteral("copy.es"));
    QVERIFY(!window.tabsWidget()->tabText(window.currentIndex()).endsWith(QLatin1Char('*')));
    QCOMPARE(QSettings().value(QStringLiteral("recentFiles")).toStringList().first(),
             QFileInfo(copy).absoluteFilePath());
    QCOMPARE(QSettings().value(QStringLiteral("lastDir")).toString(), temp.path());

    // Saving without a path through the interactive path is not tested here
    // (it opens a file dialog); saveCurrentTo covers the write itself.
    QVERIFY(window.saveCurrent());
    QVERIFY(window.outputText().contains(QStringLiteral("Saved")));
}

void TestUi::formatCurrentIsIdempotent() {
    MainWindow window;
    window.currentEditor()->setPlainText(QStringLiteral("function draw() {\nclear( 0 )\n}\n"));
    window.formatCurrent();
    const QString once = window.currentEditor()->toPlainText();
    QCOMPARE(once, QStringLiteral("function draw() {\n    clear(0)\n}\n"));
    window.formatCurrent();
    QCOMPARE(window.currentEditor()->toPlainText(), once);
    QCOMPARE(window.statusBar()->currentMessage(), QStringLiteral("Already formatted."));
    QVERIFY(window.tabsWidget()->tabText(0).endsWith(QLatin1Char('*')));
}

void TestUi::findAndReplace() {
    MainWindow window;
    CodeEditor *editor = window.currentEditor();
    editor->setPlainText(QStringLiteral("clear(0)\nclear(1)\n"));
    QTextCursor start = editor->textCursor();
    start.movePosition(QTextCursor::Start);
    editor->setTextCursor(start);

    QVERIFY(window.findInCurrent(QStringLiteral("clear")));
    QCOMPARE(editor->textCursor().selectedText(), QStringLiteral("clear"));
    QVERIFY(window.findInCurrent(QStringLiteral("clear"))); // second occurrence
    QVERIFY(window.findInCurrent(QStringLiteral("clear"), true)); // backwards wraps
    QVERIFY(!window.findInCurrent(QStringLiteral("nope")));

    QCOMPARE(window.replaceAllInCurrent(QStringLiteral("clear"), QStringLiteral("fill")), 2);
    QCOMPARE(editor->toPlainText(), QStringLiteral("fill(0)\nfill(1)\n"));
    QCOMPARE(window.replaceAllInCurrent(QStringLiteral("missing"), QStringLiteral("x")), 0);
    // Case-insensitive by default, case-sensitive when asked.
    QCOMPARE(window.replaceAllInCurrent(QStringLiteral("fill"), QStringLiteral("FILL"), true), 2);
    QCOMPARE(window.replaceAllInCurrent(QStringLiteral("fill"), QStringLiteral("fill"), false), 2);
}

void TestUi::findDialogButtonsWork() {
    MainWindow window;
    CodeEditor *editor = window.currentEditor();
    editor->setPlainText(QStringLiteral("let alpha = 1\nlet beta = alpha\n"));

    window.showFindDialog();
    auto *findEdit = window.findChild<QLineEdit *>(QStringLiteral("findEdit"));
    auto *replaceEdit = window.findChild<QLineEdit *>(QStringLiteral("replaceEdit"));
    auto *status = window.findChild<QLabel *>(QStringLiteral("findStatusLabel"));
    auto *findNext = window.findChild<QPushButton *>(QStringLiteral("findNextButton"));
    auto *findPrev = window.findChild<QPushButton *>(QStringLiteral("findPrevButton"));
    auto *replaceAll = window.findChild<QPushButton *>(QStringLiteral("replaceAllButton"));
    auto *matchCase = window.findChild<QCheckBox *>(QStringLiteral("matchCaseCheck"));
    QVERIFY(findEdit && replaceEdit && status && findNext && findPrev && replaceAll && matchCase);

    findEdit->clear();
    findNext->click();
    QCOMPARE(status->text(), QStringLiteral("Type something to find."));

    findEdit->setText(QStringLiteral("beta"));
    findNext->click();
    QCOMPARE(status->text(), QStringLiteral("Found."));
    QCOMPARE(editor->textCursor().selectedText(), QStringLiteral("beta"));

    findEdit->setText(QStringLiteral("zzz"));
    findNext->click();
    QVERIFY(status->text().contains(QStringLiteral("was not found")));

    findEdit->setText(QStringLiteral("alpha"));
    replaceEdit->setText(QStringLiteral("gamma"));
    replaceAll->click();
    QVERIFY(status->text().contains(QStringLiteral("Replaced 2 occurrence(s).")));
    QCOMPARE(editor->toPlainText(), QStringLiteral("let gamma = 1\nlet beta = gamma\n"));

    // A case-sensitive search that matches nothing reports it.
    matchCase->setChecked(true);
    replaceAll->click();
    QCOMPARE(status->text(), QStringLiteral("Nothing to replace."));
    matchCase->setChecked(false);

    findEdit->setText(QStringLiteral("gamma"));
    findPrev->click();
    QCOMPARE(status->text(), QStringLiteral("Found."));
    QCOMPARE(editor->textCursor().selectedText(), QStringLiteral("gamma"));
    window.findChild<QDialog *>(QStringLiteral("findDialog"))->hide();
}

void TestUi::settingsDialogStoresRuntimePath() {
    MainWindow window;
    auto *pathEdit = window.findChild<QLineEdit *>(QStringLiteral("runtimePathEdit"));
    auto *ok = window.findChild<QPushButton *>(QStringLiteral("settingsOkButton"));
    auto *browse = window.findChild<QPushButton *>(QStringLiteral("runtimePathBrowse"));
    QVERIFY(pathEdit && ok && browse);

    const QString fake = QStringLiteral(FAKE_BRAVO_PATH);
    QVERIFY(QFileInfo::exists(fake));
    pathEdit->setText(QDir::toNativeSeparators(fake));
    ok->click();
    QCOMPARE(QSettings().value(QStringLiteral("runtime/path")).toString(),
             QDir::toNativeSeparators(fake));
    QCOMPARE(window.resolvedRuntime(), QFileInfo(fake).absoluteFilePath());
    QVERIFY(window.outputText().contains(QStringLiteral("Settings saved")));
    auto *runtimeLabel = window.findChild<QLabel *>(QStringLiteral("runtimeLabel"));
    QVERIFY(runtimeLabel->text().startsWith(QStringLiteral("Runtime: ")));
    QVERIFY(runtimeLabel->text().contains(QStringLiteral("fake_bravo")));

    // Clearing the path returns to automatic detection.
    pathEdit->clear();
    ok->click();
    QVERIFY(QSettings().value(QStringLiteral("runtime/path")).toString().isEmpty());
    QVERIFY(window.outputText().contains(QStringLiteral("runtime path cleared")));
}

void TestUi::checkRunsTheRealRuntime() {
    EnvGuard runtime("BRAVO_RUNTIME", QByteArray(FAKE_BRAVO_PATH));
    MainWindow window;
    window.currentEditor()->setPlainText(QStringLiteral(
        "function draw() {\n"
        "    clear(0)\n"
        "}\n"));
    QCOMPARE(window.checkCurrent(), 0);
    QVERIFY(window.outputText().contains(QStringLiteral("> bravo --check")));
    QVERIFY(window.outputText().contains(QStringLiteral("(unsaved text)")));
    QVERIFY(window.outputText().contains(QStringLiteral("Exit code 0 - check passed")));
    QCOMPARE(window.bottomTabsWidget()->currentIndex(), 1);

    window.currentEditor()->setPlainText(QStringLiteral("# fail-check\n"));
    QCOMPARE(window.checkCurrent(), 1);
    QVERIFY(window.outputText().contains(QStringLiteral("2:5 - test failure")));
    QVERIFY(window.outputText().contains(QStringLiteral("Exit code 1 - check failed")));
}

// Opt-in end-to-end check: set BRAVO_REAL_RUNTIME to a real bravo.exe to run
// Check on Easy-Code's own new-file text through the actual runtime. The fake
// runtime above keeps the normal suite independent of an installed Bravo.
void TestUi::realRuntimeCheckIfAvailable() {
    const QString real = qEnvironmentVariable("BRAVO_REAL_RUNTIME").trimmed();
    if (real.isEmpty() || !QFileInfo::exists(real))
        QSKIP("Set BRAVO_REAL_RUNTIME to a real bravo.exe to run the end-to-end Check");
    EnvGuard runtime("BRAVO_RUNTIME", real.toUtf8());
    MainWindow window;
    QCOMPARE(window.checkCurrent(), 0);
    QVERIFY(window.outputText().contains(QStringLiteral("Exit code 0 - check passed")));
    // The check must not leave Bravo's save scratch folder behind in the
    // folder Easy-Code was started from.
    QVERIFY(!QDir(QDir::currentPath()).exists(QStringLiteral("bravo_saves")));
}

void TestUi::checkWithoutRuntimeExplainsWhy() {
    EnvGuard runtime("BRAVO_RUNTIME");
    EnvGuard exe("BRAVO_EXE");
    MainWindow window;
    QSettings().setValue(QStringLiteral("runtime/path"),
                        QStringLiteral("Z:/no/such/folder/bravo.exe"));
    if (!window.resolvedRuntime().isEmpty())
        QSKIP("a Bravo runtime is installed on this machine; the not-found path is covered by test_runtime");
    QCOMPARE(window.checkCurrent(), -1);
    QVERIFY(window.outputText().contains(QStringLiteral("was not found")));
    QVERIFY(window.outputText().contains(QStringLiteral("BRAVO_RUNTIME")));
    QVERIFY(!window.runCurrent());
    QVERIFY(window.outputText().contains(QStringLiteral("was not found")));
}

void TestUi::runNeedsASavedScript() {
    EnvGuard runtime("BRAVO_RUNTIME", QByteArray(FAKE_BRAVO_PATH));
    MainWindow window;
    window.currentEditor()->setPlainText(QStringLiteral("function draw() {\n    clear(0)\n}\n"));
    QVERIFY(!window.runCurrent());
    QVERIFY(window.outputText().contains(QStringLiteral("Save the script before running it.")));

    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("run_me.es"));
    QVERIFY(window.saveCurrentTo(path));
    QVERIFY(window.runCurrent());
    QVERIFY(window.outputText().contains(QStringLiteral("> bravo --dev")));
    QVERIFY(window.outputText().contains(QStringLiteral("Started the Bravo runtime.")));
}

void TestUi::shortcutsDialogExists() {
    MainWindow window;
    window.showShortcuts();
    auto *dialog = window.findChild<QDialog *>(QStringLiteral("shortcutsDialog"));
    QVERIFY(dialog != nullptr);
    auto *view = dialog->findChild<QTextBrowser *>();
    QVERIFY(view != nullptr);
    const QString text = view->toPlainText();
    QVERIFY(text.contains(QStringLiteral("Ctrl+Shift+F")));
    QVERIFY(text.contains(QStringLiteral("Ctrl+F")));
    QVERIFY(text.contains(QStringLiteral("F7")));
    QVERIFY(text.contains(QStringLiteral("F5")));
    QVERIFY(text.contains(QStringLiteral("Ctrl+O")));
    dialog->hide();

    QVERIFY(findAction(&window, QStringLiteral("&About Easy-Code")) != nullptr);
}

void TestUi::cleanTabCloses() {
    MainWindow window;
    QVERIFY(window.newFile());
    QCOMPARE(window.documentCount(), 2);
    QVERIFY(window.closeCurrentTab());
    QCOMPARE(window.documentCount(), 1);
    QVERIFY(window.closeCurrentTab());
    QCOMPARE(window.documentCount(), 0);
    QCOMPARE(window.problemListWidget()->count(), 0);
    QCOMPARE(window.findChild<QLabel *>(QStringLiteral("problemLabel"))->text(),
             QStringLiteral("No problems"));
    QCOMPARE(window.checkCurrent(), -1);
    QVERIFY(!window.runCurrent());
    // A new tab after closing everything keeps working.
    QVERIFY(window.newFile());
    QCOMPARE(window.documentCount(), 1);
}

void TestUi::actionsHaveExpectedShortcuts() {
    MainWindow window;
    struct Expect {
        const char *text;
        QKeySequence key;
    };
    const Expect expects[] = {
        {"&Check", QKeySequence(Qt::Key_F7)},
        {"&Run", QKeySequence(Qt::Key_F5)},
        {"For&mat Document", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F)},
        {"&Find...", QKeySequence(Qt::CTRL | Qt::Key_F)},
        {"&Replace...", QKeySequence(Qt::CTRL | Qt::Key_H)},
        {"&Keyboard Shortcuts", QKeySequence(Qt::Key_F1)},
        {"Find &Next", QKeySequence(Qt::Key_F3)},
        {"Find &Previous", QKeySequence(Qt::SHIFT | Qt::Key_F3)},
        {"&Open...", QKeySequence(Qt::CTRL | Qt::Key_O)},
        {"Save &As...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S)},
    };
    for (const Expect &e : expects) {
        QAction *action = findAction(&window, QString::fromLatin1(e.text));
        QVERIFY2(action != nullptr, e.text);
        QCOMPARE(action->shortcut(), e.key);
    }
}

QTEST_MAIN(TestUi)
#include "test_ui.moc"

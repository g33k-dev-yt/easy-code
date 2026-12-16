// Renders the real Easy-Code window offscreen to PNG files for the README and
// the website. Usage: easycode_screenshot <output-folder>
//
// Everything shown is the real MainWindow with real files in a temporary
// folder: no mock-ups. The window is sized 1360x830.

#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QListWidget>
#include <QTemporaryDir>

#include "ui/main_window.h"
#include "ui/theme.h"

namespace {

bool writeFile(const QString &path, const QString &text) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(text.toUtf8());
    return true;
}

void settle() {
    for (int i = 0; i < 4; ++i) QCoreApplication::processEvents();
}

} // namespace

int main(int argc, char **argv) {
    QCoreApplication::setOrganizationName(QStringLiteral("Moron Bytes"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("moronbytes.dev"));
    QCoreApplication::setApplicationName(QStringLiteral("Easy-Code-Shot"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.1"));

    QApplication app(argc, argv);
    easycode::Theme::apply(app);

    QString outDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
                              : QStringLiteral("docs/screenshots");
    QDir().mkpath(outDir);

    QTemporaryDir temp;
    if (!temp.isValid()) return 1;

    const QString demo = temp.filePath(QStringLiteral("tiny_garden_logic.es"));
    writeFile(demo,
              "# Tiny Garden logic - EasyScript demo for Easy-Code.\n"
              "\n"
              "let speed = 60\n"
              "let score = 0\n"
              "\n"
              "function init() {\n"
              "    score = 0\n"
              "}\n"
              "\n"
              "function move(dx) {\n"
              "    if dx < 0 {\n"
              "        log(\"left\")\n"
              "    } else {\n"
              "        log(\"right\")\n"
              "    }\n"
              "}\n"
              "\n"
              "function update(dt) {\n"
              "    if button(\"left\") {\n"
              "        move(-speed * dt)\n"
              "    }\n"
              "    if button(\"right\") {\n"
              "        move(speed * dt)\n"
              "    }\n"
              "    if button_pressed(\"a\") {\n"
              "        score += 1\n"
              "    }\n"
              "}\n"
              "\n"
              "function draw() {\n"
              "    clear(1)\n"
              "    rect(8, 8, 144, 104, 0)\n"
              "    text(12, 12, \"SCORE\", 7)\n"
              "    if score >= 10 {\n"
              "        text(96, 12, \"READY\", 11)\n"
              "    }\n"
              "    line(0, 112, 159, 112, 6)\n"
              "}\n");

    const QString broken = temp.filePath(QStringLiteral("broken_demo.es"));
    writeFile(broken,
              "# A script with two typical mistakes - live check finds them.\n"
              "\n"
              "let speed = 60\n"
              "\n"
              "function init() {\n"
              "    clear(0)\n"
              "}\n"
              "\n"
              "function update(dt) {\n"
              "    if button(\"left\") {\n"
              "        speed -= dt\n"
              "    }\n"
              "    txt(4, 4, \"SCORE\", 7)\n"
              "}\n"
              "\n"
              "function draw() {\n"
              "    clear(0)\n"
              "    if button(\"right\" {\n"
              "        speed += dt\n"
              "    }\n"
              "}\n");

    easycode::MainWindow window;
    window.resize(1360, 830);
    window.show();
    settle();

    window.openPath(demo);
    settle();
    window.grab().save(QDir(outDir).filePath(QStringLiteral("editor.png")));

    window.openPath(broken);
    settle();
    if (window.problemListWidget()->count() > 0) {
        window.problemListWidget()->setCurrentRow(0);
        window.activateProblem(0);
    }
    settle();
    window.grab().save(QDir(outDir).filePath(QStringLiteral("problems.png")));

    window.openPath(demo);
    settle();
    window.showFindDialog();
    settle();
    if (auto *dialog = window.findChild<QDialog *>(QStringLiteral("findDialog"))) {
        dialog->adjustSize();
        settle();
        dialog->grab().save(QDir(outDir).filePath(QStringLiteral("find.png")));
        dialog->hide();
    }
    return 0;
}
